#ifndef THREAD_H
#define THREAD_H

#define MAX_THREADS 8
#define THREAD_NAME_LEN 16
#define THREAD_PRIORITY_MIN 1
#define THREAD_PRIORITY_MAX 8
#define THREAD_PRIORITY_DEFAULT 1

enum thread_state {
    THREAD_UNUSED = 0,
    THREAD_RUNNABLE,
    THREAD_RUNNING,
};

struct thread_info {
    int id;
    char name[THREAD_NAME_LEN];
    enum thread_state state;
    int priority;
};

void thread_init(void);
int thread_create(const char *name, void (*entry)(void *), void *arg);
int thread_create_priority(const char *name, void (*entry)(void *), void *arg,
                           int priority);
void yield(void);
void schedule(void);
int thread_snapshot(struct thread_info *out, int max);
const char *thread_state_name(enum thread_state state);

#endif
