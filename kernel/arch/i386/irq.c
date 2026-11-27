
#include "irq.h"
#include "pic.h"

/* Handler table for 16 hardware IRQs */
static irq_handler_t irq_handlers[16] = { 0 };

/* Register a handler for a specific IRQ */
void irq_register_handler(uint8_t irq, irq_handler_t handler)
{
    if (irq >= 16)
    {
        return;
    }

    irq_handlers[irq] = handler;
}

/* Main hardware interrupt dispatcher */
void irq_handler(uint32_t irq)
{
    if (irq >= 16)
    {
        return;
    }

    /* Execute the registered handler */
    if (irq_handlers[irq] != 0)
    {
        irq_handlers[irq]();
    }

    /* Notify the PIC that the interrupt was handled */
    pic_send_eoi((uint8_t)irq);
}
