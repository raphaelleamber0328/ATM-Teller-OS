
#ifndef PIT_H
#define PIT_H

#include <stdint.h>

/* Initialize the Programmable Interval Timer */
void pit_initialize(uint32_t frequency);

/* Return the number of timer ticks */
uint32_t pit_get_ticks(void);

#endif
