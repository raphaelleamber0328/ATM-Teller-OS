
#include "semaphore.h"
#include "process/task.h"

/* Initialize the semaphore */
void semaphore_initialize(
    Semaphore* semaphore,
    uint32_t count)
{
    semaphore->count = count;
    semaphore->max_count = count;
    semaphore->waiting_mask = 0;
}

/* Acquire a resource permit */
int semaphore_wait(Semaphore* semaphore)
{
    int current = task_get_current();

    if (current < 0)
    {
        return -1;
    }

    /* Block when no resources are available */
    while (semaphore->count == 0)
    {
        semaphore->waiting_mask |= (1U << current);

        task_block();

        semaphore->waiting_mask &= ~(1U << current);
    }

    /* Consume one available permit */
    semaphore->count--;

    return 0;
}

/* Release a resource permit */
int semaphore_signal(Semaphore* semaphore)
{
    /* Prevent releasing too many permits */
    if (semaphore->count >= semaphore->max_count)
    {
        return -1;
    }

    semaphore->count++;

    /* Wake waiting tasks */
    for (uint32_t i = 0; i < TASK_MAX; i++)
    {
        if (semaphore->waiting_mask & (1U << i))
        {
            task_wake(i);
        }
    }

    return 0;
}

