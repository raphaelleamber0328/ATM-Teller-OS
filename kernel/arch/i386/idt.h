
#ifndef IDT_H
#define IDT_H

#include <stdint.h>

/* IDT entry structure */
struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t type_attr;
    uint16_t offset_high;
} __attribute__((packed));

/* IDT pointer structure */
struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

/* IDT contains 256 interrupt descriptors */
#define IDT_ENTRIES 256

void idt_init(void);

#endif
