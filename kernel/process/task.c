
#include "task.h"

/* Task control blocks */
static Task tasks[TASK_MAX];

/* Independent stack for every kernel task */
static uint32_t task_stacks[TASK_MAX]
                           [TASK_STACK_SIZE / sizeof(uint32_t)]
    __attribute__((aligned(16)));

/* Task management information */
static uint32_t task_count = 0;
static int current_task = -1;

/* Saved stack of the kernel dispatcher */
static uint32_t* kernel_stack_pointer = 0;

/* Assembly context-switch function */
extern void context_switch(
    uint32_t** old_stack,
    uint32_t* new_stack
);

/* Entry point for newly created tasks */
static void task_bootstrap(void)
    __attribute__((noreturn));

static void task_bootstrap(void)
{
    Task* task = &tasks[current_task];

    /* Execute the task's assigned function */
    task->entry();

    /* Mark task as completed */
    task->state = TASK_FINISHED;

    /* Return control to the kernel */
    context_switch(
        &task->stack_pointer,
        kernel_stack_pointer
    );

    /* A finished task must never resume */
    while (1)
    {
        __asm__ volatile ("cli; hlt");
    }
}

/* Initialize task management */
void task_initialize(void)
{
    task_count = 0;
    current_task = -1;
    kernel_stack_pointer = 0;

    for (uint32_t i = 0; i < TASK_MAX; i++)
    {
        tasks[i].id = 0;
        tasks[i].stack_pointer = 0;
        tasks[i].entry = 0;
        tasks[i].burst_time = 0;
        tasks[i].state = TASK_FINISHED;
    }
}

/* Create a new kernel task */
int task_create(TaskEntry entry, uint32_t burst_time)
{
    if (entry == 0 ||
        task_count >= TASK_MAX ||
        burst_time == 0)
    {
        return -1;
    }

    uint32_t index = task_count;

    Task* task = &tasks[index];

    task->id = index + 1;
    task->entry = entry;
    task->burst_time = burst_time;
    task->state = TASK_READY;

    /* Begin at the top of the task's stack */
    uint32_t* stack =
        &task_stacks[index]
                    [TASK_STACK_SIZE / sizeof(uint32_t)];

    /* Dummy return address for stack alignment */
    *--stack = 0;

    /* Initial execution address */
    *--stack = (uint32_t)(uintptr_t)task_bootstrap;

    /* Initial saved registers */
    *--stack = 0; /* EBP */
    *--stack = 0; /* EBX */
    *--stack = 0; /* ESI */
    *--stack = 0; /* EDI */

    task->stack_pointer = stack;

    task_count++;

    return (int)index;
}

/* Return the number of created tasks */
uint32_t task_get_count(void)
{
    return task_count;
}

/* Retrieve task information */
const Task* task_get(uint32_t index)
{
    if (index >= task_count)
    {
        return 0;
    }

    return &tasks[index];
}

/* Execute or resume a ready task */
int task_run(uint32_t index)
{
    if (index >= task_count ||
        current_task != -1 ||
        tasks[index].state != TASK_READY)
    {
        return -1;
    }

    current_task = (int)index;

    tasks[index].state = TASK_RUNNING;

    context_switch(
        &kernel_stack_pointer,
        tasks[index].stack_pointer
    );

    current_task = -1;

    return 0;
}

/* Voluntarily return control to the kernel */
void task_yield(void)
{
    if (current_task < 0)
    {
        return;
    }

    Task* task = &tasks[current_task];

    task->state = TASK_READY;

    context_switch(
        &task->stack_pointer,
        kernel_stack_pointer
    );
}


/* Return the currently running task index */
int task_get_current(void)
{
    return current_task;
}

/* Block the current task */
void task_block(void)
{
    if (current_task < 0)
    {
        return;
    }

    Task* task = &tasks[current_task];

    task->state = TASK_BLOCKED;

    context_switch(
        &task->stack_pointer,
        kernel_stack_pointer
    );
}

/* Wake a blocked task */
int task_wake(uint32_t index)
{
    if (index >= task_count)
    {
        return -1;
    }

    if (tasks[index].state != TASK_BLOCKED)
    {
        return -1;
    }

    tasks[index].state = TASK_READY;

    return 0;
}
