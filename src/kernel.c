#include "thread.h"
#include "trap.h"
#include "uart.h"

/* Pacing for readable demo output; QEMU virt timebase is 10 MHz. */
#define DEMO_PRINT_PERIOD 500000UL

extern void enter_supervisor(void (*entry)(void));

static inline uint64_t read_time(void)
{
    uint64_t value;

    __asm__ volatile("csrr %0, 0xc01" : "=r"(value)); /* time CSR */
    return value;
}

/* Print a whole line without being preempted in the middle of it. */
static void print_progress(const char *label, uint64_t line)
{
    __asm__ volatile("csrci sstatus, 2" : : : "memory");
    uart_puts(label);
    uart_putc(' ');
    uart_put_uint(line);
    uart_putc('\n');
    __asm__ volatile("csrsi sstatus, 2" : : : "memory");
}

/*
 * CPU-bound worker. It never calls yield(); printing is paced by polling
 * the time counter so the demo output stays readable.
 */
static void busy_worker(void *arg)
{
    const char *label = (const char *)arg;
    uint64_t line = 1;
    uint64_t next = read_time();

    for (;;) {
        uint64_t now = read_time();

        if (now >= next) {
            print_progress(label, line++);
            next = now + DEMO_PRINT_PERIOD;
        }
    }
}

/* Runs in supervisor mode after the machine-mode setup and mret. */
void kernel_main(void)
{
    uart_puts("hello from supervisor mode\n");

    thread_init();
    thread_create("worker-a", busy_worker, "A");
    thread_create("worker-b", busy_worker, "B");
    trap_init();

    /* The main thread yields forever; timer preemption switches the workers. */
    for (;;) {
        yield();
    }
}

/* Runs in machine mode after boot. */
void machine_main(void)
{
    uart_init();
    uart_puts("hello from machine mode\n");
    enter_supervisor(kernel_main);
}
