#include <stdint.h>
#include "input.h"
#include "plic.h"
#include "thread.h"
#include "trap.h"
#include "uart.h"

/* 0.1 seconds when the QEMU virt timebase runs at 10 MHz. */
#define TIMER_INTERVAL 1000000UL

#define SCAUSE_INTERRUPT (1UL << 63)
#define SCAUSE_TIMER_INT 5
#define SCAUSE_EXT_INT 9

#define SIE_STIE (1UL << 5)
#define SIE_SEIE (1UL << 9)
#define SSTATUS_SIE (1UL << 1)

/* Layout must match the save area built by trap_entry in trap.S. */
struct trapframe {
    uint64_t regs[32];
    uint64_t sepc;
    uint64_t sstatus;
    uint64_t padding[2];
};

extern void trap_entry(void);

static volatile uint64_t ticks;

static inline uint64_t read_time(void)
{
    uint64_t value;

    __asm__ volatile("csrr %0, 0xc01" : "=r"(value)); /* time CSR */
    return value;
}

static inline void write_stimecmp(uint64_t value)
{
    __asm__ volatile("csrw 0x14d, %0" : : "r"(value)); /* stimecmp CSR */
}

static void report_unexpected(struct trapframe *tf, uint64_t scause)
{
    uart_puts("\nunexpected ");
    uart_puts((scause & SCAUSE_INTERRUPT) ? "interrupt " : "exception ");
    uart_put_uint(scause & ~SCAUSE_INTERRUPT);
    uart_puts(" at sepc ");
    uart_put_uint(tf->sepc);
    uart_putc('\n');

    /* Stay idle with interrupts disabled. */
    __asm__ volatile("csrci sstatus, 2");
    for (;;) {
        __asm__ volatile("wfi");
    }
}

uint64_t timer_ticks(void)
{
    return ticks;
}

void trap_init(void)
{
    __asm__ volatile("csrw stvec, %0" : : "r"((uint64_t)(uintptr_t)trap_entry));
    write_stimecmp(read_time() + TIMER_INTERVAL);
    __asm__ volatile("csrs sie, %0" : : "r"((uint64_t)(SIE_STIE | SIE_SEIE)));
    __asm__ volatile("csrs sstatus, %0" : : "r"((uint64_t)SSTATUS_SIE));
}

void trap_handler(struct trapframe *tf)
{
    uint64_t scause;
    uint64_t code;

    __asm__ volatile("csrr %0, scause" : "=r"(scause));
    code = scause & ~SCAUSE_INTERRUPT;

    if (scause & SCAUSE_INTERRUPT) {
        if (code == SCAUSE_TIMER_INT) {
            write_stimecmp(read_time() + TIMER_INTERVAL);
            ticks++;
            schedule(); /* Time slice expired: preempt the current thread. */
            return;
        }

        if (code == SCAUSE_EXT_INT) {
            uint32_t irq = plic_claim();

            if (irq == UART0_IRQ) {
                input_handle_irq();
            }
            if (irq != 0) {
                plic_complete(irq);
            }
            return;
        }
    }

    report_unexpected(tf, scause);
}
