#include "thread.h"
#include "trap.h"
#include "uart.h"

extern void enter_supervisor(void (*entry)(void));

/* Demo worker: print five numbered lines, yielding after each one. */
static void demo_thread(void *arg)
{
    const char *label = (const char *)arg;

    for (uint64_t i = 1; i <= 5; i++) {
        uart_puts(label);
        uart_putc(' ');
        uart_put_uint(i);
        uart_putc('\n');
        yield();
    }
}

/* Runs in supervisor mode after the machine-mode setup and mret. */
void kernel_main(void)
{
    uart_puts("hello from supervisor mode\n");

    thread_init();
    thread_create("worker-a", demo_thread, "A");
    thread_create("worker-b", demo_thread, "B");
    trap_init();

    /* The main thread yields forever so the workers can run. */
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
