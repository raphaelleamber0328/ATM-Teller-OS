
#include "pic.h"

/* Write one byte to an I/O port */
static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

/* Read one byte from an I/O port */
static inline uint8_t inb(uint16_t port)
{
    uint8_t value;

    __asm__ volatile (
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}

/* Small delay for PIC I/O operations */
static void io_wait(void)
{
    outb(0x80, 0);
}

/* Remap the master and slave PIC */
void pic_remap(uint8_t offset1, uint8_t offset2)
{
    uint8_t master_mask = inb(PIC1_DATA);
    uint8_t slave_mask = inb(PIC2_DATA);

    /* Begin initialization */
    outb(PIC1_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    io_wait();

    outb(PIC2_COMMAND, PIC_ICW1_INIT | PIC_ICW1_ICW4);
    io_wait();

    /* Set interrupt vector offsets */
    outb(PIC1_DATA, offset1);
    io_wait();

    outb(PIC2_DATA, offset2);
    io_wait();

    /* Configure master/slave connection */
    outb(PIC1_DATA, 0x04);
    io_wait();

    outb(PIC2_DATA, 0x02);
    io_wait();

    /* Set 8086 mode */
    outb(PIC1_DATA, PIC_ICW4_8086);
    io_wait();

    outb(PIC2_DATA, PIC_ICW4_8086);
    io_wait();

    /* Restore original interrupt masks */
    outb(PIC1_DATA, master_mask);
    outb(PIC2_DATA, slave_mask);
}

/* Send End Of Interrupt */
void pic_send_eoi(uint8_t irq)
{
    if (irq >= 8)
    {
        outb(PIC2_COMMAND, PIC_EOI);
    }

    outb(PIC1_COMMAND, PIC_EOI);
}

/* Disable all hardware interrupts from PIC */
void pic_disable(void)
{
    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);
}


/* Mask an individual IRQ line */
void pic_set_mask(uint8_t irq)
{
    uint16_t port;
    uint8_t value;

    if (irq >= 16)
    {
        return;
    }

    if (irq < 8)
    {
        port = PIC1_DATA;
    }
    else
    {
        port = PIC2_DATA;
        irq -= 8;
    }

    value = inb(port) | (uint8_t)(1U << irq);
    outb(port, value);
}

/* Unmask an individual IRQ line */
void pic_clear_mask(uint8_t irq)
{
    uint16_t port;
    uint8_t value;

    if (irq >= 16)
    {
        return;
    }

    if (irq < 8)
    {
        port = PIC1_DATA;
    }
    else
    {
        port = PIC2_DATA;
        irq -= 8;
    }

    value = inb(port) & (uint8_t)~(1U << irq);
    outb(port, value);
}
