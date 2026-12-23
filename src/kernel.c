#include "input.h"
#include "plic.h"
#include "thread.h"
#include "trap.h"
#include "uart.h"

extern void enter_supervisor(void (*entry)(void));

/* Wait for received bytes from the interrupt-fed input buffer and echo them. */
static void echo_thread(void *arg)
{
    (void)arg;
    uart_puts("keyboard echo ready\n");

    for (;;) {
        int c = input_getc();

        if (c == '\r' || c == '\n') {
            uart_puts("\r\n");
        } else {
            uart_putc((char)c);
        }
    }
}

/* Runs in supervisor mode after the machine-mode setup and mret. */
void kernel_main(void)
{
    uart_puts("hello from supervisor mode\n");

    thread_init();
    thread_create("echo", echo_thread, 0);

    plic_init();
    uart_enable_rx_irq();
    trap_init();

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
