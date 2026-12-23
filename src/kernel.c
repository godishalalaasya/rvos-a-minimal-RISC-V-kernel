#include "uart.h"

void kernel_main(void)
{
    uart_init();
    uart_puts("hello\n");

    for (;;) {
        __asm__ volatile("wfi");
    }
}
