
#include "pit.h"

#include "arch/i386/irq.h"
#include "arch/i386/pic.h"

/* PIT hardware ports */
#define PIT_COMMAND 0x43
#define PIT_CHANNEL0 0x40

/* PIT base frequency */
#define PIT_BASE_FREQUENCY 1193182U

/* System timer tick counter */
static volatile uint32_t timer_ticks = 0;

/* Write one byte to a hardware port */
static inline void pit_outb(uint16_t port, uint8_t value)
{
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

/* Timer interrupt handler */
static void pit_handler(void)
{
    timer_ticks++;
}

/* Initialize the PIT */
void pit_initialize(uint32_t frequency)
{
    if (frequency == 0)
    {
        return;
    }

    /* Calculate the timer divisor */
    uint32_t divisor = PIT_BASE_FREQUENCY / frequency;

    if (divisor < 1)
    {
        divisor = 1;
    }

    if (divisor > 65535)
    {
        divisor = 65535;
    }

    /* Register the timer interrupt handler */
    irq_register_handler(0, pit_handler);

    /* Configure PIT channel 0:
       Channel 0, low/high byte, square wave mode */
    pit_outb(PIT_COMMAND, 0x36);

    /* Send divisor low byte */
    pit_outb(PIT_CHANNEL0, (uint8_t)(divisor & 0xFF));

    /* Send divisor high byte */
    pit_outb(PIT_CHANNEL0, (uint8_t)((divisor >> 8) & 0xFF));

    /* Enable only timer IRQ0 */
    pic_clear_mask(0);
}

/* Return current timer tick count */
uint32_t pit_get_ticks(void)
{
    return timer_ticks;
}
