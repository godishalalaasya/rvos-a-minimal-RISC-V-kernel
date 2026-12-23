#include <stdint.h>
#include "thread.h"

#define THREAD_STACK_SIZE 8192
#define SSTATUS_SIE (1UL << 1)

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
    int priority; /* Higher numbers run first; ties rotate round-robin. */
};

extern void switch_context(struct context *old, struct context *next);
extern void thread_trampoline(void);

static struct thread threads[MAX_THREADS];
static struct thread *current;
static int current_index;

/* Disable supervisor interrupts and return the previous SIE bit. */
static uint64_t irq_save(void)
{
    uint64_t old;

    __asm__ volatile("csrrci %0, sstatus, 2" : "=r"(old) : : "memory");
    return old;
}

static void irq_restore(uint64_t old)
{
    if (old & SSTATUS_SIE) {
        __asm__ volatile("csrsi sstatus, 2" : : : "memory");
    } else {
        __asm__ volatile("csrci sstatus, 2" : : : "memory");
    }
}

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
    threads[0].priority = THREAD_PRIORITY_DEFAULT;
    threads[0].state = THREAD_RUNNING;
    current = &threads[0];
    current_index = 0;
}

int thread_create(const char *name, void (*entry)(void *), void *arg)
{
    return thread_create_priority(name, entry, arg, THREAD_PRIORITY_DEFAULT);
}

int thread_create_priority(const char *name, void (*entry)(void *), void *arg,
                           int priority)
{
    uint64_t flags;
    int id;
    struct thread *t;

    if (entry == 0 || priority < THREAD_PRIORITY_MIN ||
        priority > THREAD_PRIORITY_MAX) {
        return -1;
    }

    flags = irq_save();

    for (id = 1; id < MAX_THREADS; id++) {
        if (threads[id].state == THREAD_UNUSED) {
            break;
        }
    }
    if (id == MAX_THREADS) {
        irq_restore(flags);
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
    t->priority = priority;
    t->state = THREAD_RUNNABLE;

    irq_restore(flags);
    return id;
}

/* Pick the highest-priority runnable thread; ties keep round-robin order. */
static struct thread *pick_next(void)
{
    struct thread *best = 0;

    for (int step = 1; step <= MAX_THREADS; step++) {
        int idx = (current_index + step) % MAX_THREADS;
        struct thread *t = &threads[idx];

        if (t->state != THREAD_RUNNABLE) {
            continue;
        }
        if (best == 0 || t->priority > best->priority) {
            best = t;
        }
    }
    return best;
}

void schedule(void)
{
    uint64_t flags = irq_save();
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

    irq_restore(flags);
}

void yield(void)
{
    schedule();
}

/* Copy the active thread table for commands such as ps. */
int thread_snapshot(struct thread_info *out, int max)
{
    uint64_t flags = irq_save();
    int count = 0;

    for (int i = 0; i < MAX_THREADS && count < max; i++) {
        if (threads[i].state == THREAD_UNUSED) {
            continue;
        }
        out[count].id = i;
        copy_name(out[count].name, threads[i].name);
        out[count].state = threads[i].state;
        out[count].priority = threads[i].priority;
        count++;
    }

    irq_restore(flags);
    return count;
}

const char *thread_state_name(enum thread_state state)
{
    switch (state) {
    case THREAD_RUNNABLE:
        return "runnable";
    case THREAD_RUNNING:
        return "running";
    default:
        return "unused";
    }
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
