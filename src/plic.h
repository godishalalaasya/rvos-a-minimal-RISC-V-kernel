#ifndef PLIC_H
#define PLIC_H

#include <stdint.h>

#define UART0_IRQ 10

void plic_init(void);
uint32_t plic_claim(void);
void plic_complete(uint32_t irq);

#endif
