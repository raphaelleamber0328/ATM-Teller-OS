
#ifndef MUTEX_H
#define MUTEX_H

#include <stdint.h>

typedef struct
{
    int locked;
    int owner;
    uint32_t waiting_mask;

} Mutex;

/* Initialize a mutex */
void mutex_initialize(Mutex* mutex);

/* Acquire a mutex */
int mutex_lock(Mutex* mutex);

/* Release a mutex */
int mutex_unlock(Mutex* mutex);

#endif
