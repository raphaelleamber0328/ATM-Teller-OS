
#ifndef IRQ_H
#define IRQ_H

#include <stdint.h>

/* Hardware IRQ handler function type */
typedef void (*irq_handler_t)(void);

/* Register a handler for a hardware IRQ */
void irq_register_handler(uint8_t irq, irq_handler_t handler);

/* Handle a hardware interrupt */
void irq_handler(uint32_t irq);

#endif
