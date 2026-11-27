
#include "idt.h"

/* Default interrupt handler */
extern void isr_default(void);

/* Assembly exception handler table */
extern void (*isr_stub_table[])(void);

/* Assembly hardware IRQ handler table */
extern void (*irq_stub_table[])(void);

/* Interrupt Descriptor Table */
static struct idt_entry idt[IDT_ENTRIES];

/* IDT pointer */
static struct idt_ptr idtp;

/* Configure one IDT entry */
static void idt_set_gate(uint8_t num, uint32_t handler)
{
    idt[num].offset_low = handler & 0xFFFF;
    idt[num].selector = 0x08;
    idt[num].zero = 0;
    idt[num].type_attr = 0x8E;
    idt[num].offset_high = (handler >> 16) & 0xFFFF;
}

/* Initialize and load the IDT */
void idt_init(void)
{
    /* Initialize all entries with default handler */
    for (int i = 0; i < IDT_ENTRIES; i++)
    {
        idt_set_gate(
            i,
            (uint32_t)(uintptr_t)isr_default
        );
    }

    /* Install individual CPU exception handlers */
    for (int i = 0; i < 32; i++)
    {
        idt_set_gate(
            i,
            (uint32_t)(uintptr_t)isr_stub_table[i]
        );
    }

    /* Install hardware IRQ handlers (IDT entries 32-47) */
for (int i = 0; i < 16; i++)
{
    idt_set_gate(
        32 + i,
        (uint32_t)(uintptr_t)irq_stub_table[i]
    );
}

    /* Configure IDT pointer */
    idtp.limit = sizeof(idt) - 1;
    idtp.base = (uint32_t)(uintptr_t)&idt;

    /* Load IDT */
    __asm__ volatile ("lidt %0" : : "m"(idtp));
}
