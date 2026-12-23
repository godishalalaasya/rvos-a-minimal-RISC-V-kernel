#include <stdint.h>
#include "plic.h"

/* QEMU virt PLIC, supervisor-mode context for hart 0 (context 1). */
#define PLIC_BASE 0x0c000000UL
#define PLIC_PRIORITY(irq) (PLIC_BASE + 4UL * (irq))
#define PLIC_ENABLE_CONTEXT1 (PLIC_BASE + 0x2080UL)
#define PLIC_THRESHOLD_CONTEXT1 (PLIC_BASE + 0x201000UL)
#define PLIC_CLAIM_CONTEXT1 (PLIC_BASE + 0x201004UL)

static inline void plic_write(unsigned long addr, uint32_t value)
{
    *(volatile uint32_t *)addr = value;
}

static inline uint32_t plic_read(unsigned long addr)
{
    return *(volatile uint32_t *)addr;
}

void plic_init(void)
{
    plic_write(PLIC_PRIORITY(UART0_IRQ), 1);
    plic_write(PLIC_ENABLE_CONTEXT1, 1U << UART0_IRQ);
    plic_write(PLIC_THRESHOLD_CONTEXT1, 0);
}

uint32_t plic_claim(void)
{
    return plic_read(PLIC_CLAIM_CONTEXT1);
}

void plic_complete(uint32_t irq)
{
    plic_write(PLIC_CLAIM_CONTEXT1, irq);
}
