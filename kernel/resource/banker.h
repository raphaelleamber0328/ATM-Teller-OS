
#ifndef BANKER_H
#define BANKER_H

#include <stdint.h>

#define BANKER_TELLERS 3
#define BANKER_RESOURCES 3

typedef enum
{
    BANKER_GRANTED,
    BANKER_INVALID_REQUEST,
    BANKER_UNAVAILABLE,
    BANKER_UNSAFE
} BankerResult;

typedef struct
{
    uint32_t available[BANKER_RESOURCES];

    uint32_t maximum[BANKER_TELLERS]
                    [BANKER_RESOURCES];

    uint32_t allocation[BANKER_TELLERS]
                       [BANKER_RESOURCES];

    uint32_t need[BANKER_TELLERS]
                 [BANKER_RESOURCES];

} Banker;

/* Initialize resource management */
void banker_initialize(Banker* banker);

/* Check whether the current state is safe */
int banker_is_safe(
    const Banker* banker,
    uint32_t safe_sequence[BANKER_TELLERS]
);

/* Request resources for a teller */
BankerResult banker_request(
    Banker* banker,
    uint32_t teller,
    const uint32_t request[BANKER_RESOURCES]
);

/* Release resources held by a teller */
int banker_release(
    Banker* banker,
    uint32_t teller,
    const uint32_t release[BANKER_RESOURCES]
);

#endif
