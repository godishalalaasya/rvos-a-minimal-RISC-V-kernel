#include "shell.h"
#include "input.h"
#include "thread.h"
#include "trap.h"
#include "uart.h"

#define SHELL_LINE_SIZE 80

/* QEMU virt test finisher: writing the pass code exits QEMU successfully. */
#define QEMU_TEST_FINISHER 0x100000UL
#define QEMU_TEST_PASS 0x5555U

static int streq(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b) {
        a++;
        b++;
    }
    return *a == *b;
}

static void print_padded(const char *s, int width)
{
    int used = 0;

    while (*s != '\0') {
        uart_putc(*s++);
        used++;
    }
    while (used < width) {
        uart_putc(' ');
        used++;
    }
}

static void print_uint_padded(uint64_t value, int width)
{
    char digits[21];
    int count = 0;

    do {
        digits[count++] = (char)('0' + (value % 10));
        value /= 10;
    } while (value != 0);

    while (count > 0) {
        uart_putc(digits[--count]);
        width--;
    }
    while (width > 0) {
        uart_putc(' ');
        width--;
    }
}

static void shell_help(void)
{
    uart_puts("Commands:\r\n"
              "  help    show this help\r\n"
              "  ps      list threads\r\n"
              "  uptime  show time since boot\r\n"
              "  halt    stop QEMU\r\n");
}

static void shell_ps(void)
{
    struct thread_info info[MAX_THREADS];
    int count = thread_snapshot(info, MAX_THREADS);

    print_padded("ID", 4);
    print_padded("NAME", THREAD_NAME_LEN);
    uart_puts("STATE\r\n");

    for (int i = 0; i < count; i++) {
        print_uint_padded((uint64_t)info[i].id, 4);
        print_padded(info[i].name, THREAD_NAME_LEN);
        uart_puts(thread_state_name(info[i].state));
        uart_puts("\r\n");
    }
}

static void shell_uptime(void)
{
    uint64_t ticks = timer_ticks();

    uart_puts("uptime: ");
    uart_put_uint(ticks / TIMER_TICKS_PER_SECOND);
    uart_putc('.');
    uart_put_uint(ticks % TIMER_TICKS_PER_SECOND);
    uart_puts("s (");
    uart_put_uint(ticks);
    uart_puts(" ticks)\r\n");
}

static void shell_halt(void)
{
    /* Stop preemption, report shutdown, then ask QEMU to exit. */
    __asm__ volatile("csrci sstatus, 2" : : : "memory");
    uart_puts("rvos: halting\r\n");
    *(volatile uint32_t *)QEMU_TEST_FINISHER = QEMU_TEST_PASS;

    for (;;) {
        __asm__ volatile("wfi");
    }
}

static void run_command(char *line)
{
    char *cmd = line;
    char *end;

    while (*cmd == ' ' || *cmd == '\t') {
        cmd++;
    }

    end = cmd;
    while (*end != '\0') {
        end++;
    }
    while (end > cmd && (end[-1] == ' ' || end[-1] == '\t')) {
        end--;
    }
    *end = '\0';

    if (*cmd == '\0') {
        return;
    }

    if (streq(cmd, "help")) {
        shell_help();
    } else if (streq(cmd, "ps")) {
        shell_ps();
    } else if (streq(cmd, "uptime")) {
        shell_uptime();
    } else if (streq(cmd, "halt")) {
        shell_halt();
    } else {
        uart_puts("unknown command: ");
        uart_puts(cmd);
        uart_puts("\r\ntype 'help' for a list of commands\r\n");
    }
}

void shell_thread(void *arg)
{
    char line[SHELL_LINE_SIZE];
    int length = 0;

    (void)arg;

    uart_puts("rvos shell ready\r\n");
    uart_puts("rvos> ");

    for (;;) {
        int c = input_getc();

        if (c == '\r' || c == '\n') {
            uart_puts("\r\n");
            line[length] = '\0';
            run_command(line);
            length = 0;
            uart_puts("rvos> ");
        } else if (c == 0x7f || c == '\b') {
            if (length > 0) {
                length--;
                uart_puts("\b \b");
            }
        } else if (c >= 0x20 && c < 0x7f) {
            if (length < SHELL_LINE_SIZE - 1) {
                line[length++] = (char)c;
                uart_putc((char)c);
            }
        }
    }
}
