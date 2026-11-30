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
#include "sync/mutex.h"
#include "sync/semaphore.h"
#include "resource/banker.h"
#include "teller/teller.h"
#include "banking/history.h"
#define ENABLE_STARTUP_TESTS 0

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


/* Shared resources for mutex testing */
static Mutex test_mutex;
static uint32_t shared_balance = 10000;
static int mutex_test_failed = 0;

/* Teller 1 deposits 500 */
static void mutex_teller_one(void)
{
    vga_write("Teller 1: Requesting lock.\n");

    if (mutex_lock(&test_mutex) != 0)
    {
        mutex_test_failed = 1;
        return;
    }

    vga_write("Teller 1: Lock acquired.\n");

    uint32_t balance = shared_balance;

    vga_write("Teller 1: Pausing while holding lock.\n");

    task_yield();

    shared_balance = balance + 500;

    vga_write("Teller 1: Deposited 500.\n");

    if (mutex_unlock(&test_mutex) != 0)
    {
        mutex_test_failed = 1;
    }

    vga_write("Teller 1: Lock released.\n");
}

/* Teller 2 deposits 200 */
static void mutex_teller_two(void)
{
    vga_write("Teller 2: Requesting lock.\n");

    if (mutex_lock(&test_mutex) != 0)
    {
        mutex_test_failed = 1;
        return;
    }

    vga_write("Teller 2: Lock acquired.\n");

    shared_balance += 200;

    vga_write("Teller 2: Deposited 200.\n");

    if (mutex_unlock(&test_mutex) != 0)
    {
        mutex_test_failed = 1;
    }

    vga_write("Teller 2: Lock released.\n");
}

/* Test mutex contention and synchronization */
static void test_mutex_synchronization(void)
{
    vga_clear();

    vga_write("========================================\n");
    vga_write("         MUTEX SYNCHRONIZATION TEST\n");
    vga_write("========================================\n\n");

    task_initialize();
    mutex_initialize(&test_mutex);

    shared_balance = 10000;
    mutex_test_failed = 0;

    vga_write("Initial balance: 10000\n\n");

    int first = task_create(mutex_teller_one, 5);
    int second = task_create(mutex_teller_two, 3);

    if (first < 0 || second < 0)
    {
        vga_write("Task creation FAILED.\n");
        return;
    }

    /* Teller 1 acquires the mutex and yields */
    task_run((uint32_t)first);

    /* Teller 2 attempts to acquire the mutex */
    task_run((uint32_t)second);

    /* Verify that Teller 2 is actually blocked */
    if (task_get((uint32_t)second)->state == TASK_BLOCKED)
    {
        vga_write("Teller 2: BLOCKED as expected.\n");
    }
    else
    {
        vga_write("Blocking test FAILED.\n");
        mutex_test_failed = 1;
    }

    /* Resume Teller 1 and release the mutex */
    task_run((uint32_t)first);

    /* Verify that Teller 2 has been awakened */
    if (task_get((uint32_t)second)->state == TASK_READY)
    {
        vga_write("Teller 2: Successfully awakened.\n");
    }
    else
    {
        vga_write("Wake test FAILED.\n");
        mutex_test_failed = 1;
    }

    /* Execute remaining ready tasks */
    scheduler_run();

    if (shared_balance == 10700 &&
        !mutex_test_failed &&
        task_get((uint32_t)first)->state == TASK_FINISHED &&
        task_get((uint32_t)second)->state == TASK_FINISHED &&
        !test_mutex.locked)
    {
        vga_write("\nFinal balance: 10700\n");
        vga_write("MUTEX TEST PASSED!\n");
    }
    else
    {
        vga_write("\nMUTEX TEST FAILED!\n");
    }

    vga_write("\nPress Enter to continue.");

    while (keyboard_getchar() != '\n')
    {
        __asm__ volatile ("hlt");
    }
}


/* Shared resources for semaphore testing */
static Semaphore cash_dispensers;
static int semaphore_test_failed = 0;

/* Teller 1 */
static void semaphore_teller_one(void)
{
    vga_write("Teller 1: Requesting dispenser.\n");

    if (semaphore_wait(&cash_dispensers) != 0)
    {
        semaphore_test_failed = 1;
        return;
    }

    vga_write("Teller 1: Dispenser acquired.\n");

    task_yield();

    if (semaphore_signal(&cash_dispensers) != 0)
    {
        semaphore_test_failed = 1;
        return;
    }

    vga_write("Teller 1: Dispenser released.\n");
}

/* Teller 2 */
static void semaphore_teller_two(void)
{
    vga_write("Teller 2: Requesting dispenser.\n");

    if (semaphore_wait(&cash_dispensers) != 0)
    {
        semaphore_test_failed = 1;
        return;
    }

    vga_write("Teller 2: Dispenser acquired.\n");

    task_yield();

    if (semaphore_signal(&cash_dispensers) != 0)
    {
        semaphore_test_failed = 1;
        return;
    }

    vga_write("Teller 2: Dispenser released.\n");
}

/* Teller 3 */
static void semaphore_teller_three(void)
{
    vga_write("Teller 3: Requesting dispenser.\n");

    if (semaphore_wait(&cash_dispensers) != 0)
    {
        semaphore_test_failed = 1;
        return;
    }

    vga_write("Teller 3: Dispenser acquired.\n");

    if (semaphore_signal(&cash_dispensers) != 0)
    {
        semaphore_test_failed = 1;
        return;
    }

    vga_write("Teller 3: Dispenser released.\n");
}

/* Test semaphore resource management */
static void test_semaphore_synchronization(void)
{
    vga_clear();

    vga_write("========================================\n");
    vga_write("         SEMAPHORE TEST\n");
    vga_write("========================================\n\n");

    task_initialize();

    semaphore_initialize(&cash_dispensers, 2);

    semaphore_test_failed = 0;

    vga_write("Available dispensers: 2\n\n");

    int first = task_create(semaphore_teller_one, 5);
    int second = task_create(semaphore_teller_two, 3);
    int third = task_create(semaphore_teller_three, 2);

    if (first < 0 || second < 0 || third < 0)
    {
        vga_write("Task creation FAILED.\n");
        return;
    }

    /* Occupy both dispensers */
    task_run((uint32_t)first);
    task_run((uint32_t)second);

    if (cash_dispensers.count != 0)
    {
        semaphore_test_failed = 1;
    }

    /* Teller 3 attempts to acquire a dispenser */
    task_run((uint32_t)third);

    if (task_get((uint32_t)third)->state == TASK_BLOCKED)
    {
        vga_write("Teller 3: BLOCKED as expected.\n");
    }
    else
    {
        semaphore_test_failed = 1;
        vga_write("Blocking test FAILED.\n");
    }

    /* Teller 1 releases its dispenser */
    task_run((uint32_t)first);

    if (task_get((uint32_t)third)->state == TASK_READY)
    {
        vga_write("Teller 3: Successfully awakened.\n");
    }
    else
    {
        semaphore_test_failed = 1;
        vga_write("Wake test FAILED.\n");
    }

    /* Finish the remaining tasks using SJF */
    scheduler_run();

    if (!semaphore_test_failed &&
        cash_dispensers.count == 2 &&
        cash_dispensers.waiting_mask == 0 &&
        task_get((uint32_t)first)->state == TASK_FINISHED &&
        task_get((uint32_t)second)->state == TASK_FINISHED &&
        task_get((uint32_t)third)->state == TASK_FINISHED)
    {
        vga_write("\nAvailable dispensers: 2\n");
        vga_write("SEMAPHORE TEST PASSED!\n");
    }
    else
    {
        vga_write("\nSEMAPHORE TEST FAILED!\n");
    }

    vga_write("\nPress Enter to continue.");

    while (keyboard_getchar() != '\n')
    {
        __asm__ volatile ("hlt");
    }
}


/* Banker's Algorithm test resources */
static Banker test_banker;

/* Display the safe sequence */
static void display_safe_sequence(void)
{
    uint32_t sequence[BANKER_TELLERS];

    if (!banker_is_safe(&test_banker, sequence))
    {
        vga_write("No safe sequence exists.\n");
        return;
    }

    vga_write("Safe sequence: ");

    for (uint32_t i = 0; i < BANKER_TELLERS; i++)
    {
        if (sequence[i] == 0)
        {
            vga_write("T1");
        }
        else if (sequence[i] == 1)
        {
            vga_write("T2");
        }
        else
        {
            vga_write("T3");
        }

        if (i + 1 < BANKER_TELLERS)
        {
            vga_write(" -> ");
        }
    }

    vga_write("\n");
}

/* Test Banker's Algorithm */
static void test_banker_algorithm(void)
{
    vga_clear();

    vga_write("========================================\n");
    vga_write("        BANKER'S ALGORITHM TEST\n");
    vga_write("========================================\n\n");

    banker_initialize(&test_banker);

    int passed = 1;

    uint32_t request[BANKER_RESOURCES] = {1, 0, 0};

    uint32_t invalid[BANKER_RESOURCES] = {4, 0, 0};

    uint32_t unavailable[BANKER_RESOURCES] = {3, 0, 0};

    /* Check initial system safety */
    if (banker_is_safe(&test_banker, 0))
    {
        vga_write("Initial state: SAFE\n");
        display_safe_sequence();
    }
    else
    {
        passed = 0;
    }

    /* Teller 1 requests one dispenser */
    if (banker_request(&test_banker, 0, request)
        == BANKER_GRANTED)
    {
        vga_write("T1 request: GRANTED\n");
    }
    else
    {
        passed = 0;
    }

    /* Teller 2 makes an unsafe request */
    if (banker_request(&test_banker, 1, request)
        == BANKER_UNSAFE)
    {
        vga_write("T2 request: DENIED (Unsafe)\n");
    }
    else
    {
        passed = 0;
    }

    /* Verify unsafe allocation was rolled back */
    if (test_banker.available[0] == 2 &&
        test_banker.allocation[1][0] == 0 &&
        test_banker.need[1][0] == 3 &&
        banker_is_safe(&test_banker, 0))
    {
        vga_write("Allocation rollback: PASSED\n");
    }
    else
    {
        passed = 0;
    }

    /* Check invalid resource request */
    if (banker_request(&test_banker, 1, invalid)
        == BANKER_INVALID_REQUEST)
    {
        vga_write("Invalid request: DENIED\n");
    }
    else
    {
        passed = 0;
    }

    /* Check unavailable resources */
    if (banker_request(&test_banker, 1, unavailable)
        == BANKER_UNAVAILABLE)
    {
        vga_write("Unavailable request: DENIED\n");
    }
    else
    {
        passed = 0;
    }

    /* Teller 1 releases its dispenser */
    if (banker_release(&test_banker, 0, request) == 0)
    {
        vga_write("T1 released resources.\n");
    }
    else
    {
        passed = 0;
    }

    /* Teller 2 retries the request */
    if (banker_request(&test_banker, 1, request)
        == BANKER_GRANTED)
    {
        vga_write("T2 retry: GRANTED\n");
        display_safe_sequence();
    }
    else
    {
        passed = 0;
    }

    /* Teller 2 releases its resources */
    if (banker_release(&test_banker, 1, request) != 0)
    {
        passed = 0;
    }

    /* Verify final resource restoration */
    if (test_banker.available[0] != 3 ||
        test_banker.available[1] != 2 ||
        test_banker.available[2] != 2)
    {
        passed = 0;
    }

    for (uint32_t t = 0; t < BANKER_TELLERS; t++)
    {
        for (uint32_t r = 0; r < BANKER_RESOURCES; r++)
        {
            if (test_banker.allocation[t][r] != 0 ||
                test_banker.need[t][r] !=
                test_banker.maximum[t][r])
            {
                passed = 0;
            }
        }
    }

    if (passed)
    {
        vga_write("Resources restored successfully.\n");
        vga_write("\nBANKER'S ALGORITHM TEST PASSED!\n");
    }
    else
    {
        vga_write("\nBANKER'S ALGORITHM TEST FAILED!\n");
    }

    vga_write("\nPress Enter to continue.");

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

history_initialize();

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
/* Optional kernel self-tests */
if (ENABLE_STARTUP_TESTS)
{
    test_context_switch();
    test_sjf_scheduler();
    test_mutex_synchronization();
    test_semaphore_synchronization();
    test_banker_algorithm();
    teller_run_demo();
}


/* Start the ATM interface */

vga_clear();
shell_run();

/* Keep the kernel running after shell exit */
while (1)
{
asm volatile ("hlt");
}
}