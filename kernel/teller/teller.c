
#include <stdint.h>

#include "teller.h"
#include "banking/account.h"
#include "banking/banking.h"
#include "banking/history.h"
#include "process/task.h"
#include "process/scheduler.h"
#include "sync/mutex.h"
#include "sync/semaphore.h"
#include "resource/banker.h"
#include "drivers/video/vga.h"
#include "drivers/keyboard/keyboard.h"

/* Shared teller resources */
static Mutex account_mutex;
static Semaphore printers;
static Banker resource_manager;

static Account* demo_account;
static uint32_t banker_waiting;
static uint32_t observed_balance;
static int demo_failed;
static int show_resource_logs = 0;
static uint32_t unsafe_requests;

/* Resources required by each transaction */
static const uint32_t resources[BANKER_RESOURCES] =
{
    1, 1, 1
};

/* Request resources through Banker's Algorithm */
static int acquire_resources(uint32_t teller)
{
    while (1)
    {
        BankerResult result = banker_request(
            &resource_manager,
            teller,
            resources
        );

        if (result == BANKER_GRANTED)
        {
            if (show_resource_logs)
            {
                vga_write("  Banker: GRANTED\n");
            }

            return 0;
        }

        if (result == BANKER_INVALID_REQUEST)
        {
            demo_failed = 1;
            return -1;
        }

        if (result == BANKER_UNSAFE)
        {
            unsafe_requests++;
            vga_write("  Banker: UNSAFE - waiting\n");
        }
        else
        {
            vga_write("  Banker: Resources unavailable\n");
        }

        int current = task_get_current();

        if (current < 0)
        {
            return -1;
        }

        banker_waiting |= (1U << current);

        task_block();

        banker_waiting &= ~(1U << current);
    }
}

/* Release resources and awaken waiting tellers */
static void release_resources(uint32_t teller)
{
    if (banker_release(
            &resource_manager,
            teller,
            resources) != 0)
    {
        demo_failed = 1;
        return;
    }

    for (uint32_t i = 0; i < TASK_MAX; i++)
    {
        if (banker_waiting & (1U << i))
        {
            task_wake(i);
        }
    }
}

/* Acquire all transaction permissions */
static int begin_transaction(uint32_t teller)
{
    if (acquire_resources(teller) != 0)
    {
        demo_failed = 1;
        return -1;
    }

    if (semaphore_wait(&printers) != 0)
    {
        release_resources(teller);
        demo_failed = 1;
        return -1;
    }

    if (mutex_lock(&account_mutex) != 0)
    {
        semaphore_signal(&printers);
        release_resources(teller);
        demo_failed = 1;
        return -1;
    }

    return 0;
}

/* Release all transaction permissions */
static void end_transaction(uint32_t teller)
{
    if (mutex_unlock(&account_mutex) != 0)
    {
        demo_failed = 1;
    }

    if (semaphore_signal(&printers) != 0)
    {
        demo_failed = 1;
    }

    release_resources(teller);
}

/* Teller 1: Deposit 500 */
static void teller_one_task(void)
{
    vga_write("T1: Deposit 500\n");

    if (begin_transaction(0) != 0)
    {
        return;
    }

    /* Allow other tellers to request resources */
    task_yield();

    if (banking_deposit(
            demo_account->account_number,
            500) == BANKING_SUCCESS)
    {
        vga_write("T1: Deposit successful.\n");
    }
    else
    {
        demo_failed = 1;
    }

    end_transaction(0);
}

/* Teller 2: Withdraw 200 */
static void teller_two_task(void)
{
    vga_write("T2: Withdraw 200\n");

    if (begin_transaction(1) != 0)
    {
        return;
    }

    if (banking_withdraw(
            demo_account->account_number,
            200) == BANKING_SUCCESS)
    {
        vga_write("T2: Withdrawal successful.\n");
    }
    else
    {
        demo_failed = 1;
    }

    end_transaction(1);
}

/* Teller 3: Check balance */
static void teller_three_task(void)
{
    vga_write("T3: Check balance\n");

    if (begin_transaction(2) != 0)
    {
        return;
    }

    if (banking_balance(
            demo_account->account_number,
            &observed_balance) == BANKING_SUCCESS)
    {
        vga_write("T3: Balance retrieved.\n");
    }
    else
    {
        demo_failed = 1;
    }

    end_transaction(2);
}

/* Integrated multiple teller demonstration */
void teller_run_demo(void)
{
    show_resource_logs = 1;

    vga_clear();

    vga_write("========================================\n");
    vga_write("       MULTIPLE TELLER DEMO\n");
    vga_write("========================================\n\n");

    demo_account = account_get_by_index(0);

    if (demo_account == 0)
    {
        vga_write("Demo account not found.\n");
        return;
    }

    /* Save the customer's original balance */
    uint32_t original_balance = demo_account->balance;

    /* Establish a predictable test balance */
    demo_account->balance = 10000;

    task_initialize();

    mutex_initialize(&account_mutex);
    semaphore_initialize(&printers, 2);
    banker_initialize(&resource_manager);

    banker_waiting = 0;
    observed_balance = 0;
    unsafe_requests = 0;
    demo_failed = 0;

    int first = task_create(teller_one_task, 5);
    int second = task_create(teller_two_task, 3);
    int third = task_create(teller_three_task, 2);

    if (first < 0 || second < 0 || third < 0)
    {
        demo_account->balance = original_balance;
        vga_write("Task creation FAILED.\n");
        return;
    }

    vga_write("Initial balance: 10000\n\n");

    /* Start T1 to establish resource contention */
    if (task_run((uint32_t)first) != 0)
    {
        demo_failed = 1;
    }

    /* Schedule the remaining ready tasks */
    scheduler_run();

    /* Verify all tellers completed */
    for (uint32_t i = 0; i < task_get_count(); i++)
    {
        if (task_get(i)->state != TASK_FINISHED)
        {
            demo_failed = 1;
        }
    }

    /* Verify the transaction results */
    if (demo_account->balance != 10300 ||
        observed_balance != 10500 ||
        unsafe_requests == 0)
    {
        demo_failed = 1;
    }

    /* Verify synchronization resources */
    if (account_mutex.locked ||
        printers.count != 2 ||
        printers.waiting_mask != 0 ||
        banker_waiting != 0)
    {
        demo_failed = 1;
    }

    /* Verify Banker's Algorithm resources */
    if (resource_manager.available[0] != 3 ||
        resource_manager.available[1] != 2 ||
        resource_manager.available[2] != 2)
    {
        demo_failed = 1;
    }

    if (!banker_is_safe(&resource_manager, 0))
    {
        demo_failed = 1;
    }

    if (!demo_failed)
    {
        vga_write("\nFinal balance: 10300\n");
        vga_write("MULTIPLE TELLER TEST PASSED!\n");
    }
    else
    {
        vga_write("\nMULTIPLE TELLER TEST FAILED!\n");
    }

    /* Restore the original customer balance */
    demo_account->balance = original_balance;

    vga_write("Original balance restored.\n");

    vga_write("\nPress Enter to continue.");

    while (keyboard_getchar() != '\n')
    {
        __asm__ volatile ("hlt");
    }
}


/* Customer transaction types */
typedef enum
{
    TELLER_BALANCE,
    TELLER_DEPOSIT,
    TELLER_WITHDRAW
} TellerOperation;

/* Information about the current customer request */
typedef struct
{
    TellerOperation operation;
    const char* account_number;
    uint32_t amount;
    uint32_t balance;
    BankingResult result;

} TellerRequest;

static TellerRequest customer_request;

/* Execute a customer request as a kernel task */
static void customer_transaction_task(void)
{
    if (begin_transaction(0) != 0)
    {
        customer_request.result = BANKING_SYSTEM_ERROR;
        return;
    }

    switch (customer_request.operation)
    {
        case TELLER_BALANCE:

            customer_request.result = banking_balance(
                customer_request.account_number,
                &customer_request.balance
            );

            break;

        case TELLER_DEPOSIT:

            customer_request.result = banking_deposit(
                customer_request.account_number,
                customer_request.amount
            );

            break;

        case TELLER_WITHDRAW:

            customer_request.result = banking_withdraw(
                customer_request.account_number,
                customer_request.amount
            );

            break;

        default:

            customer_request.result = BANKING_SYSTEM_ERROR;
            break;
    }

    /* Record successful transactions while holding the mutex */
    if (customer_request.result == BANKING_SUCCESS &&
        customer_request.operation != TELLER_BALANCE)
    {
        Account* account = account_find(
            customer_request.account_number
        );

        if (account != 0)
        {
            history_record(
                account->account_id,
                customer_request.operation == TELLER_DEPOSIT
                    ? HISTORY_DEPOSIT
                    : HISTORY_WITHDRAWAL,
                customer_request.amount,
                account->balance
            );
        }
    }

    /* Release the mutex, semaphore and Banker resources */
    end_transaction(0);
}

/* Submit a customer request to the scheduler */
static BankingResult execute_customer_request(
    TellerOperation operation,
    const char* account_number,
    uint32_t amount,
    uint32_t* balance)
{
    /* This function must run from the shell/kernel context */
    if (task_get_current() != -1)
    {
        return BANKING_SYSTEM_ERROR;
    }

    if (account_number == 0)
    {
        return BANKING_ACCOUNT_NOT_FOUND;
    }

    if (operation == TELLER_BALANCE && balance == 0)
    {
        return BANKING_INVALID_AMOUNT;
    }

    show_resource_logs = 0;
    
    customer_request.operation = operation;
    customer_request.account_number = account_number;
    customer_request.amount = amount;
    customer_request.balance = 0;
    customer_request.result = BANKING_SYSTEM_ERROR;

    /* Initialize task and resource management */
    task_initialize();

    mutex_initialize(&account_mutex);
    semaphore_initialize(&printers, 2);
    banker_initialize(&resource_manager);

    banker_waiting = 0;
    unsafe_requests = 0;
    demo_failed = 0;

    /* Estimated CPU burst for each operation */
    uint32_t burst_time = 3;

    if (operation == TELLER_BALANCE)
    {
        burst_time = 1;
    }
    else if (operation == TELLER_WITHDRAW)
    {
        burst_time = 5;
    }

    int task = task_create(
        customer_transaction_task,
        burst_time
    );

    if (task < 0)
    {
        return BANKING_SYSTEM_ERROR;
    }

    /* Dispatch the transaction through SJF */
    scheduler_run();

    const Task* completed = task_get((uint32_t)task);

    if (completed == 0 ||
        completed->state != TASK_FINISHED)
    {
        return BANKING_SYSTEM_ERROR;
    }

    if (demo_failed)
    {
        vga_write("\nWarning: Resource management error.\n");
    }

    if (customer_request.result == BANKING_SUCCESS &&
        balance != 0)
    {
        *balance = customer_request.balance;
    }

    return customer_request.result;
}

/* Scheduled balance inquiry */
BankingResult teller_balance(
    const char* account_number,
    uint32_t* balance)
{
    return execute_customer_request(
        TELLER_BALANCE,
        account_number,
        0,
        balance
    );
}

/* Scheduled deposit */
BankingResult teller_deposit(
    const char* account_number,
    uint32_t amount)
{
    return execute_customer_request(
        TELLER_DEPOSIT,
        account_number,
        amount,
        0
    );
}

/* Scheduled withdrawal */
BankingResult teller_withdraw(
    const char* account_number,
    uint32_t amount)
{
    return execute_customer_request(
        TELLER_WITHDRAW,
        account_number,
        amount,
        0
    );
}

