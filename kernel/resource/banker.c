
#include "banker.h"

/* Initialize the Banker's Algorithm */
void banker_initialize(Banker* banker)
{
    const uint32_t resources[BANKER_RESOURCES] =
    {
        3, 2, 2
    };

    const uint32_t maximum[BANKER_TELLERS]
                          [BANKER_RESOURCES] =
    {
        {3, 2, 2},
        {3, 2, 2},
        {2, 2, 2}
    };

    for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
    {
        banker->available[r] = resources[r];
    }

    for (uint32_t t = 0; t < BANKER_TELLERS; t++)
    {
        for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
        {
            banker->maximum[t][r] = maximum[t][r];

            banker->allocation[t][r] = 0;

            banker->need[t][r] = maximum[t][r];
        }
    }
}

/* Safety algorithm */
int banker_is_safe(
    const Banker* banker,
    uint32_t safe_sequence[BANKER_TELLERS])
{
    uint32_t work[BANKER_RESOURCES];

    int finished[BANKER_TELLERS] = {0};

    uint32_t completed = 0;

    /* Copy available resources */
    for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
    {
        work[r] = banker->available[r];
    }

    while (completed < BANKER_TELLERS)
    {
        int found = 0;

        for (uint32_t t = 0; t < BANKER_TELLERS; t++)
        {
            if (finished[t])
            {
                continue;
            }

            int can_finish = 1;

            /* Check whether this teller can finish */
            for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
            {
                if (banker->need[t][r] > work[r])
                {
                    can_finish = 0;
                    break;
                }
            }

            if (can_finish)
            {
                /* Simulate releasing allocated resources */
                for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
                {
                    work[r] += banker->allocation[t][r];
                }

                finished[t] = 1;

                if (safe_sequence != 0)
                {
                    safe_sequence[completed] = t;
                }

                completed++;
                found = 1;
            }
        }

        /* No remaining teller can finish */
        if (!found)
        {
            return 0;
        }
    }

    return 1;
}

/* Resource request algorithm */
BankerResult banker_request(
    Banker* banker,
    uint32_t teller,
    const uint32_t request[BANKER_RESOURCES])
{
    if (teller >= BANKER_TELLERS)
    {
        return BANKER_INVALID_REQUEST;
    }

    /* Check against the declared maximum need */
    for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
    {
        if (request[r] > banker->need[teller][r])
        {
            return BANKER_INVALID_REQUEST;
        }
    }

    /* Check resource availability */
    for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
    {
        if (request[r] > banker->available[r])
        {
            return BANKER_UNAVAILABLE;
        }
    }

    /* Tentatively allocate resources */
    for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
    {
        banker->available[r] -= request[r];

        banker->allocation[teller][r] += request[r];

        banker->need[teller][r] -= request[r];
    }

    /* Grant the request only if the state is safe */
    if (banker_is_safe(banker, 0))
    {
        return BANKER_GRANTED;
    }

    /* Roll back unsafe allocation */
    for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
    {
        banker->available[r] += request[r];

        banker->allocation[teller][r] -= request[r];

        banker->need[teller][r] += request[r];
    }

    return BANKER_UNSAFE;
}

/* Release allocated resources */
int banker_release(
    Banker* banker,
    uint32_t teller,
    const uint32_t release[BANKER_RESOURCES])
{
    if (teller >= BANKER_TELLERS)
    {
        return -1;
    }

    /* Prevent releasing resources that are not held */
    for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
    {
        if (release[r] > banker->allocation[teller][r])
        {
            return -1;
        }
    }

    for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
    {
        banker->available[r] += release[r];

        banker->allocation[teller][r] -= release[r];

        banker->need[teller][r] += release[r];
    }

    return 0;
}
