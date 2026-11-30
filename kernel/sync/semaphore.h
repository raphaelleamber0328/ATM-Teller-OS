
#ifndef SEMAPHORE_H
#define SEMAPHORE_H

#include <stdint.h>

typedef struct
{
    uint32_t count;
    uint32_t max_count;
    uint32_t waiting_mask;

} Semaphore;

/* Initialize a counting semaphore */
void semaphore_initialize(
    Semaphore* semaphore,
    uint32_t count
);

/* Acquire a resource permit */
int semaphore_wait(Semaphore* semaphore);

/* Release a resource permit */
int semaphore_signal(Semaphore* semaphore);

#endif
