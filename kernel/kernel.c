#include <stdint.h>

#include "arch/i386/gdt.h"
#include "arch/i386/idt.h"
#include "arch/i386/pic.h"
#include "drivers/video/vga.h"
#include "drivers/timer/pit.h"
#include "drivers/keyboard/keyboard.h"
#include "shell/shell.h"
#include "banking/account.h"
#include "process/task.h"
#include "process/scheduler.h"

static void teller_one(void)
{
    volatile uint32_t value = 100;

    vga_write("Teller 1: Started.\n");

    task_yield();

    if (value == 100)
    {
        vga_write("Teller 1: Resumed. Stack preserved.\n");
    }
    else
    {
        vga_write("Teller 1: Stack test FAILED.\n");
    }
}

static void teller_two(void)
{
    volatile uint32_t value = 200;

    vga_write("Teller 2: Started.\n");

    task_yield();

    if (value == 200)
    {
        vga_write("Teller 2: Resumed. Stack preserved.\n");
    }
    else
    {
        vga_write("Teller 2: Stack test FAILED.\n");
    }
}

static void test_context_switch(void)
{
    vga_clear();

    vga_write("========================================\n");
    vga_write("       CONTEXT SWITCHING TEST\n");
    vga_write("========================================\n\n");

    task_initialize();

    int first = task_create(teller_one, 5);
    int second = task_create(teller_two, 3);

    if (first < 0 || second < 0)
    {
        vga_write("Task creation FAILED.\n");
        return;
    }

    task_run((uint32_t)first);
    task_run((uint32_t)second);

    task_run((uint32_t)first);
    task_run((uint32_t)second);

    const Task* a = task_get((uint32_t)first);
    const Task* b = task_get((uint32_t)second);

    if (a->state == TASK_FINISHED &&
        b->state == TASK_FINISHED)
    {
        vga_write("\nBoth tasks finished successfully.\n");
    }
    else
    {
        vga_write("\nTask completion FAILED.\n");
    }

    vga_write("\nPress Enter to open the ATM interface.");

    while (keyboard_getchar() != '\n')
    {
        __asm__ volatile ("hlt");
    }
}

static void sjf_teller_one(void)
{
    vga_write("Teller 1: Executing (Burst: 5)\n");
    vga_write("Teller 1: Finished.\n");
}

static void sjf_teller_two(void)
{
    vga_write("Teller 2: Executing (Burst: 3)\n");
    vga_write("Teller 2: Finished.\n");
}

static void sjf_teller_three(void)
{
    vga_write("Teller 3: Executing (Burst: 2)\n");
    vga_write("Teller 3: Finished.\n");
}

static void test_sjf_scheduler(void)
{
    vga_clear();

    vga_write("========================================\n");
    vga_write("         SJF SCHEDULING TEST\n");
    vga_write("========================================\n\n");

    task_initialize();

    if (task_create(sjf_teller_one, 5) < 0 ||
        task_create(sjf_teller_two, 3) < 0 ||
        task_create(sjf_teller_three, 2) < 0)
    {
        vga_write("Task creation FAILED.\n");
        return;
    }

    vga_write("Tasks created in order: 1, 2, 3\n");
    vga_write("Expected SJF order: 3, 2, 1\n\n");

    scheduler_run();

    int passed = 1;

    for (uint32_t i = 0; i < task_get_count(); i++)
    {
        if (task_get(i)->state != TASK_FINISHED)
        {
            passed = 0;
        }
    }

    if (passed)
    {
        vga_write("\nAll scheduled tasks completed.\n");
    }
    else
    {
        vga_write("\nScheduling test FAILED.\n");
    }

    vga_write("\nPress Enter to open the ATM interface.");

    while (keyboard_getchar() != '\n')
    {
        __asm__ volatile ("hlt");
    }
}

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

/* Test kernel-level task switching */
test_context_switch();

test_sjf_scheduler();

/* Start the ATM interface */
shell_run();

/* Keep the kernel running after shell exit */
while (1)
{
asm volatile ("hlt");
}
}