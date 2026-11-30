
#ifndef TASK_H
#define TASK_H

#include <stdint.h>

#define TASK_MAX 4
#define TASK_STACK_SIZE 4096

typedef enum
{
    TASK_READY,
    TASK_RUNNING,
    TASK_BLOCKED,
    TASK_FINISHED
} TaskState;

typedef void (*TaskEntry)(void);

typedef struct
{
    uint32_t id;
    uint32_t* stack_pointer;
    TaskEntry entry;
    uint32_t burst_time;
    TaskState state;
} Task;

void task_initialize(void);

int task_create(TaskEntry entry, uint32_t burst_time);

uint32_t task_get_count(void);

const Task* task_get(uint32_t index);

int task_run(uint32_t index);

void task_yield(void);

int task_get_current(void);

void task_block(void);

int task_wake(uint32_t index);

#endif
