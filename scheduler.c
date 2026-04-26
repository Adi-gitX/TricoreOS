#include <stdio.h>
#include <stddef.h>
#include <sys/time.h>
#include "scheduler.h"
#include "string.h"

typedef struct {
    int     id;
    char    name[16];
    int     interval_ms;
    long    last_run_ms;
    int     tick_count;
    task_fn fn;
    int     running;
} Task;

static Task tasks[SCHED_MAX_TASKS];
static int  next_id = 0;

static long now_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

static void counter_tick(int n) {
    printf("\n[counter] tick #%d\n", n);
}

void scheduler_init(void) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        tasks[i].running = 0;
    }
    printf("[sched] Scheduler ready. No tasks running. Type 'start' to launch the counter.\n");
}

int scheduler_start_counter(int interval_ms) {
    return scheduler_add("counter", interval_ms, counter_tick);
}

int scheduler_add(const char *name, int interval_ms, task_fn fn) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        if (!tasks[i].running) {
            tasks[i].id          = next_id++;
            my_strncpy(tasks[i].name, name, 15);
            tasks[i].name[15]    = '\0';
            tasks[i].interval_ms = interval_ms;
            tasks[i].last_run_ms = now_ms();
            tasks[i].tick_count  = 0;
            tasks[i].fn          = fn;
            tasks[i].running     = 1;
            return tasks[i].id;
        }
    }
    return -1;
}

int scheduler_kill(int id) {
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        if (tasks[i].running && tasks[i].id == id) {
            tasks[i].running = 0;
            return 1;
        }
    }
    return 0;
}

int scheduler_tick(void) {
    long now   = now_ms();
    int  fired = 0;
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        if (!tasks[i].running) continue;
        if (now - tasks[i].last_run_ms >= tasks[i].interval_ms) {
            tasks[i].tick_count++;
            tasks[i].last_run_ms = now;
            if (tasks[i].fn) tasks[i].fn(tasks[i].tick_count);
            fired = 1;
        }
    }
    return fired;
}

void scheduler_list(void) {
    int count = 0;
    printf("┌─────┬──────────────────┬───────────┬──────────┐\n");
    printf("│ ID  │ Name             │ Every(ms) │  Ticks   │\n");
    printf("├─────┼──────────────────┼───────────┼──────────┤\n");
    for (int i = 0; i < SCHED_MAX_TASKS; i++) {
        if (!tasks[i].running) continue;
        printf("│ %3d │ %-16s │ %9d │ %8d │\n",
               tasks[i].id, tasks[i].name, tasks[i].interval_ms, tasks[i].tick_count);
        count++;
    }
    if (count == 0) {
        printf("│     │  (no tasks)      │           │          │\n");
    }
    printf("└─────┴──────────────────┴───────────┴──────────┘\n");
    printf("  %d task(s) running.\n", count);
}
