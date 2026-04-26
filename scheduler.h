#ifndef TRICOREOS_SCHEDULER_H
#define TRICOREOS_SCHEDULER_H

#define SCHED_MAX_TASKS 8

typedef void (*task_fn)(int tick_count);

void scheduler_init(void);
int  scheduler_start_counter(int interval_ms);
int  scheduler_add (const char *name, int interval_ms, task_fn fn);
int  scheduler_kill(int id);
int  scheduler_tick(void);
void scheduler_list(void);

#endif
