#include <stdint.h>


#include "arch/i386/gdt.h"
#include "arch/i386/idt.h"
#include "arch/i386/pic.h"
#include "drivers/video/vga.h"
#include "drivers/timer/pit.h"
#include "drivers/keyboard/keyboard.h"
#include "shell/shell.h"
#include "banking/account.h"

void kernel_main(void)
{
/* Disable CPU interrupts during initialization */
asm volatile ("cli");

/* Initialize CPU segmentation */
gdt_init();

/* Initialize interrupt descriptor table */
idt_init();

/* Remap PIC hardware interrupts */
pic_remap(PIC1_OFFSET, PIC2_OFFSET);

/* Mask all hardware interrupts */
pic_disable();

/* Initialize VGA text output */
vga_initialize();

account_initialize();

/* Initialize PIT at 100 Hz */
pit_initialize(100);

/* Initialize keyboard driver */
keyboard_initialize();

/* Display startup information */
vga_write("================================\n");
vga_write("        ATM TELLER OS\n");
vga_write("================================\n");
vga_write("\n");

vga_write("Kernel initialized successfully.\n");
vga_write("VGA text output is working!\n");
vga_write("\n");

vga_write("PIC remapped successfully.\n");
vga_write("PIT initialized at 100 Hz.\n");
vga_write("Timer IRQ0 enabled.\n");
vga_write("Keyboard IRQ1 enabled.\n");
vga_write("\n");

vga_write("System is ready.\n");

/* Enable CPU hardware interrupts */
asm volatile ("sti");

/* Verify timer interrupts */
while (pit_get_ticks() < 100)
{
asm volatile ("hlt");
}

vga_write("\n");
vga_write("Timer interrupt test PASSED!\n");
vga_write("100 timer ticks received.\n");

/* Start the command-line shell */
shell_run();

/* Keep the kernel running after shell exit */
while (1)
{
asm volatile ("hlt");
}
}