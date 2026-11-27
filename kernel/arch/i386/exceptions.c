
#include "exceptions.h"

/* VGA text-mode video memory */
static volatile uint16_t *video_memory =
    (volatile uint16_t *)0xB8000;

/* Display a character on screen */
static void print_char(int position, char character)
{
    video_memory[position] =
        (uint16_t)character | (uint16_t)(0x0F << 8);
}

/* Display a string on screen */
static void print_string(int position, const char *text)
{
    while (*text)
    {
        print_char(position++, *text++);
    }
}

/* CPU exception names */
static const char *exception_names[] = {
    "Division By Zero",
    "Debug",
    "Non-Maskable Interrupt",
    "Breakpoint",
    "Overflow",
    "Bound Range Exceeded",
    "Invalid Opcode",
    "Device Not Available",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Invalid TSS",
    "Segment Not Present",
    "Stack-Segment Fault",
    "General Protection Fault",
    "Page Fault",
    "Reserved",
    "x87 Floating-Point Exception",
    "Alignment Check",
    "Machine Check",
    "SIMD Floating-Point Exception",
    "Virtualization Exception",
    "Reserved"
};

/* Handle CPU exceptions */
void exception_handler(struct exception_frame *frame)
{
    __asm__ volatile ("cli");

    /* Clear the screen */
    for (int i = 0; i < 80 * 25; i++)
    {
        video_memory[i] = 0x0F20;
    }

    print_string(0, "ATM TELLER OS - CPU EXCEPTION");

    print_string(160, "Exception: ");

    if (frame->interrupt_number < 22)
    {
        print_string(
            171,
            exception_names[frame->interrupt_number]
        );
    }
    else
    {
        print_string(171, "Unknown Exception");
    }

    print_string(320, "System halted.");

    /* Stop execution */
    while (1)
    {
        __asm__ volatile ("hlt");
    }
}
