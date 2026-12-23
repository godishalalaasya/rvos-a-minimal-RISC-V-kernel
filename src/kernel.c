#include "plic.h"
#include "shell.h"
#include "thread.h"
#include "trap.h"
#include "uart.h"

extern void enter_supervisor(void (*entry)(void));

/* Runs in supervisor mode after the machine-mode setup and mret. */
void kernel_main(void)
{
    uart_puts("hello from supervisor mode\n");

    thread_init();
    thread_create("shell", shell_thread, 0);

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
