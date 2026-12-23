#include <stdint.h>
#include "thread.h"

#define MAX_THREADS 8
#define THREAD_STACK_SIZE 8192
#define THREAD_NAME_LEN 16

enum thread_state {
    THREAD_UNUSED = 0,
    THREAD_RUNNABLE,
    THREAD_RUNNING,
};

/* Register layout must match switch_context in switch.S. */
struct context {
    uint64_t ra;
    uint64_t sp;
    uint64_t s[12]; /* s0-s11 */
};

struct thread {
    struct context context;
    uint8_t stack[THREAD_STACK_SIZE] __attribute__((aligned(16)));
    char name[THREAD_NAME_LEN];
    enum thread_state state;
};

extern void switch_context(struct context *old, struct context *next);
extern void thread_trampoline(void);

static struct thread threads[MAX_THREADS];
static struct thread *current;
static int current_index;

static void copy_name(char *dst, const char *src)
{
    int i = 0;

    if (src != 0) {
        while (i < THREAD_NAME_LEN - 1 && src[i] != '\0') {
            dst[i] = src[i];
            i++;
        }
    }
    dst[i] = '\0';
}

/* Adopt the current boot context as thread 0 ("main"). */
void thread_init(void)
{
    copy_name(threads[0].name, "main");
    threads[0].state = THREAD_RUNNING;
    current = &threads[0];
    current_index = 0;
}

int thread_create(const char *name, void (*entry)(void *), void *arg)
{
    int id;
    struct thread *t;

    if (entry == 0) {
        return -1;
    }

    for (id = 1; id < MAX_THREADS; id++) {
        if (threads[id].state == THREAD_UNUSED) {
            break;
        }
    }
    if (id == MAX_THREADS) {
        return -1;
    }

    t = &threads[id];
    copy_name(t->name, name);
    t->context.ra = (uint64_t)(uintptr_t)thread_trampoline;
    t->context.sp = (uint64_t)(uintptr_t)(t->stack + THREAD_STACK_SIZE);
    for (int i = 0; i < 12; i++) {
        t->context.s[i] = 0;
    }
    t->context.s[0] = (uint64_t)(uintptr_t)entry;
    t->context.s[1] = (uint64_t)(uintptr_t)arg;
    t->state = THREAD_RUNNABLE;

    return id;
}

static struct thread *pick_next(void)
{
    for (int step = 1; step <= MAX_THREADS; step++) {
        int idx = (current_index + step) % MAX_THREADS;

        if (threads[idx].state == THREAD_RUNNABLE) {
            return &threads[idx];
        }
    }
    return 0;
}

static void schedule(void)
{
    struct thread *prev = current;
    struct thread *next;

    if (prev->state == THREAD_RUNNING) {
        prev->state = THREAD_RUNNABLE;
    }

    next = pick_next();
    if (next == 0) {
        next = prev;
    }

    next->state = THREAD_RUNNING;
    current = next;
    current_index = (int)(next - threads);

    if (next != prev) {
        switch_context(&prev->context, &next->context);
    }
}

void yield(void)
{
    schedule();
}

/* Called by thread_trampoline when a new thread runs for the first time. */
void thread_run(void (*entry)(void *), void *arg)
{
    entry(arg);

    current->state = THREAD_UNUSED;
    schedule();

    /* An exited thread must never resume. */
    for (;;) {
        __asm__ volatile("wfi");
    }
}
