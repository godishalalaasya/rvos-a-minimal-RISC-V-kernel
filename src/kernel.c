#include "trap.h"
#include "uart.h"

extern void enter_supervisor(void (*entry)(void));

/* Runs in supervisor mode after the machine-mode setup and mret. */
void kernel_main(void)
{
    uart_puts("hello from supervisor mode\n");
    trap_init();

    for (;;) {
        __asm__ volatile("wfi");
    }
}

/* Runs in machine mode after boot. */
void machine_main(void)
{
    uart_init();
    uart_puts("hello from machine mode\n");
    enter_supervisor(kernel_main);
}
