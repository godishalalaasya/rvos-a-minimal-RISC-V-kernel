#include "input.h"
#include "uart.h"

#define INPUT_BUFFER_SIZE 64

static volatile unsigned char buffer[INPUT_BUFFER_SIZE];
static volatile unsigned int head;
static volatile unsigned int tail;

/* Called from the external-interrupt trap handler. */
void input_handle_irq(void)
{
    int c;

    while ((c = uart_read_char()) >= 0) {
        unsigned int next = (head + 1U) % INPUT_BUFFER_SIZE;

        if (next != tail) {
            buffer[head] = (unsigned char)c;
            head = next;
        }
    }
}

/* Block in the caller's thread until one byte is available. */
int input_getc(void)
{
    for (;;) {
        if (tail != head) {
            int c = (int)buffer[tail];

            tail = (tail + 1U) % INPUT_BUFFER_SIZE;
            return c;
        }
        __asm__ volatile("wfi");
    }
}
