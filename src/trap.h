#ifndef TRAP_H
#define TRAP_H

#include <stdint.h>

/* Timer interrupts are configured to fire 10 times per second. */
#define TIMER_TICKS_PER_SECOND 10U

void trap_init(void);
uint64_t timer_ticks(void);

#endif
