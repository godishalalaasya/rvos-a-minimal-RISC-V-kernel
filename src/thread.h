#ifndef THREAD_H
#define THREAD_H

void thread_init(void);
int thread_create(const char *name, void (*entry)(void *), void *arg);
void yield(void);
void schedule(void);

#endif
