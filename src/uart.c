#include <stdint.h>
#include "uart.h"

/* QEMU virt machine: 16550-compatible UART0. */
#define UART0_BASE 0x10000000UL

#define UART_RBR 0 /* Receive buffer register (read) */
#define UART_THR 0 /* Transmit holding register (write) */
#define UART_IER 1 /* Interrupt enable register */
#define UART_FCR 2 /* FIFO control register (write) */
#define UART_LCR 3 /* Line control register */
#define UART_LSR 5 /* Line status register */

#define IER_RX_AVAIL (1U << 0) /* Received data available interrupt */
#define LSR_DR (1U << 0)       /* Receiver data ready */
#define LSR_THRE (1U << 5)     /* Transmitter holding register empty */

static inline void uart_write(unsigned long reg, uint8_t value)
{
    *(volatile uint8_t *)(UART0_BASE + reg) = value;
}

static inline uint8_t uart_read(unsigned long reg)
{
    return *(volatile uint8_t *)(UART0_BASE + reg);
}

void uart_init(void)
{
    uart_write(UART_IER, 0x00); /* Polled mode for now: no interrupts. */
    uart_write(UART_LCR, 0x03); /* 8 data bits, no parity, 1 stop bit. */
    uart_write(UART_FCR, 0x07); /* Enable and clear the FIFOs. */
}

void uart_putc(char c)
{
    while ((uart_read(UART_LSR) & LSR_THRE) == 0) {
        /* Wait until the transmitter can accept another byte. */
    }
    uart_write(UART_THR, (uint8_t)c);
}

void uart_puts(const char *s)
{
    while (*s != '\0') {
        uart_putc(*s++);
    }
}

void uart_enable_rx_irq(void)
{
    uart_write(UART_IER, IER_RX_AVAIL);
}

int uart_read_char(void)
{
    if ((uart_read(UART_LSR) & LSR_DR) == 0) {
        return -1;
    }
    return (int)uart_read(UART_RBR);
}

void uart_put_uint(uint64_t value)
{
    char digits[21];
    int count = 0;

    do {
        digits[count++] = (char)('0' + (value % 10));
        value /= 10;
    } while (value != 0);

    while (count > 0) {
        uart_putc(digits[--count]);
    }
}
