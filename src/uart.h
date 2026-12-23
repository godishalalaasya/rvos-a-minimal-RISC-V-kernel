#include <stdint.h>

#ifndef UART_H
#define UART_H

void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);
void uart_put_uint(uint64_t value);
void uart_enable_rx_irq(void);
int uart_read_char(void);

#endif
