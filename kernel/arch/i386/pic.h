
#ifndef PIC_H
#define PIC_H

#include <stdint.h>

/* PIC I/O ports */
#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1

/* PIC initialization commands */
#define PIC_EOI       0x20
#define PIC_ICW1_INIT 0x10
#define PIC_ICW1_ICW4 0x01
#define PIC_ICW4_8086 0x01

/* Hardware interrupt offsets */
#define PIC1_OFFSET 0x20
#define PIC2_OFFSET 0x28

/* PIC functions */
void pic_remap(uint8_t offset1, uint8_t offset2);
void pic_send_eoi(uint8_t irq);
void pic_disable(void);

/* Enable or disable an individual IRQ line */
void pic_set_mask(uint8_t irq);
void pic_clear_mask(uint8_t irq);

#endif
