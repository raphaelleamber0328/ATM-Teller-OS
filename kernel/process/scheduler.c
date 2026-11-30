
#include <stdint.h>

#include "scheduler.h"
#include "task.h"

/* Select the shortest ready task */
int scheduler_select_next(void)
{
    int selected = -1;
    uint32_t shortest_burst = UINT32_MAX;

    for (uint32_t i = 0; i < task_get_count(); i++)
    {
        const Task* task = task_get(i);

        if (task == 0 || task->state != TASK_READY)
        {
            continue;
        }

        if (selected == -1 ||
            task->burst_time < shortest_burst)
        {
            shortest_burst = task->burst_time;
            selected = (int)i;
        }
    }

    return selected;
}

/* Run ready tasks using SJF scheduling */
void scheduler_run(void)
{
    while (1)
    {
        int next = scheduler_select_next();

        if (next < 0)
        {
            return;
        }

        if (task_run((uint32_t)next) != 0)
        {
            return;
        }
    }
}
