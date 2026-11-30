
#include "mutex.h"
#include "process/task.h"

/* Initialize the mutex */
void mutex_initialize(Mutex* mutex)
{
    mutex->locked = 0;
    mutex->owner = -1;
    mutex->waiting_mask = 0;
}

/* Acquire the mutex */
int mutex_lock(Mutex* mutex)
{
    int current = task_get_current();

    if (current < 0)
    {
        return -1;
    }

    /* Prevent recursive locking */
    if (mutex->owner == current)
    {
        return -1;
    }

    /* Wait while another task owns the mutex */
    while (mutex->locked)
    {
        mutex->waiting_mask |= (1U << current);

        task_block();

        mutex->waiting_mask &= ~(1U << current);
    }

    mutex->locked = 1;
    mutex->owner = current;

    return 0;
}

/* Release the mutex */
int mutex_unlock(Mutex* mutex)
{
    int current = task_get_current();

    /* Only the owner can release the mutex */
    if (current < 0 ||
        !mutex->locked ||
        mutex->owner != current)
    {
        return -1;
    }

    mutex->locked = 0;
    mutex->owner = -1;

    /* Wake tasks waiting for this mutex */
    for (uint32_t i = 0; i < TASK_MAX; i++)
    {
        if (mutex->waiting_mask & (1U << i))
        {
            task_wake(i);
        }
    }

    return 0;
}
