
#include <stdint.h>

#include "shell.h"
#include "drivers/keyboard/keyboard.h"
#include "drivers/video/vga.h"
#include "banking/account.h"
#include "banking/banking.h"
#include "banking/history.h"
#include "teller/teller.h"

#define INPUT_SIZE 32

/* Read a line of keyboard input */
static uint32_t read_line(const char* prompt, char* buffer, uint32_t size)
{
    uint32_t length = 0;

    vga_write(prompt);

    while (1)
    {
        int input = keyboard_getchar();

        if (input < 0)
        {
            continue;
        }

        char c = (char)input;

        if (c == '\n')
        {
            vga_put_char('\n');
            buffer[length] = '\0';
            return length;
        }

        if (c == '\b')
        {
            if (length > 0)
            {
                length--;
                buffer[length] = '\0';
                vga_backspace();
            }

            continue;
        }

        if (length < size - 1)
        {
            buffer[length++] = c;
            buffer[length] = '\0';
            vga_put_char(c);
        }
    }
}

/* Convert a numeric string into an unsigned integer */
static int parse_amount(const char* text, uint32_t* result)
{
    uint32_t value = 0;

    if (*text == '\0')
    {
        return 0;
    }

    while (*text)
    {
        if (*text < '0' || *text > '9')
        {
            return 0;
        }

        uint32_t digit = (uint32_t)(*text - '0');

        if (value > (UINT32_MAX - digit) / 10)
        {
            return 0;
        }

        value = value * 10 + digit;
        text++;
    }

    if (value == 0)
    {
        return 0;
    }

    *result = value;
    return 1;
}

/* Display an unsigned integer */
static void print_number(uint32_t number)
{
    char digits[10];
    uint32_t count = 0;

    if (number == 0)
    {
        vga_put_char('0');
        return;
    }

    while (number > 0)
    {
        digits[count++] = '0' + (number % 10);
        number /= 10;
    }

    while (count > 0)
    {
        vga_put_char(digits[--count]);
    }
}

/* Display a banking error */
static void display_banking_error(BankingResult result)
{
    switch (result)
    {
        case BANKING_ACCOUNT_NOT_FOUND:
            vga_write("Account not found.\n");
            break;

        case BANKING_INVALID_AMOUNT:
            vga_write("Invalid transaction amount.\n");
            break;

        case BANKING_INSUFFICIENT_FUNDS:
            vga_write("Insufficient funds.\n");
            break;

        case BANKING_BALANCE_OVERFLOW:
            vga_write("Balance limit exceeded.\n");
            break;

        default:
            vga_write("Transaction failed.\n");
            break;
    }
}

/* Wait for the user to press Enter */
static void wait_for_enter(void)
{
    char buffer[2];

    read_line("\nPress Enter to continue...", buffer, sizeof(buffer));
}

/* Display the ATM welcome screen */
static void display_welcome(void)
{
    vga_clear();

    vga_write("========================================\n");
    vga_write("             ATM TELLER OS\n");
    vga_write("========================================\n\n");

    vga_write("       Welcome to ATM Teller OS!\n\n");
    vga_write("Please enter your six-digit account number.\n\n");
}

/* Display the transaction menu */
static void display_menu(const char* account_name)
{
    vga_clear();

    vga_write("========================================\n");
    vga_write("              ATM TELLER OS\n");
    vga_write("========================================\n\n");

    vga_write("Welcome, ");
    vga_write(account_name);
    vga_write("!\n\n");

    vga_write("             TRANSACTIONS\n");
    vga_write("----------------------------------------\n");
    vga_write("  1. Check Balance\n");
    vga_write("  2. Deposit\n");
    vga_write("  3. Withdraw\n");
    vga_write("  4. Logout\n");
    vga_write("  5. Multiple Teller Simulation\n");
    vga_write("  6. Transaction History\n");
    vga_write("----------------------------------------\n\n");
}

/* Check the logged-in account's balance */
static void check_balance(const char* account_number)
{
    uint32_t balance = 0;

    BankingResult result =
        banking_balance(account_number, &balance);

    vga_write("\n");

    if (result == BANKING_SUCCESS)
    {
        vga_write("Your current balance is: ");
        print_number(balance);
        vga_write("\n");
    }
    else
    {
        display_banking_error(result);
    }

    wait_for_enter();
}

/* Perform a deposit or withdrawal */
static void perform_transaction(
    const char* account_number,
    int is_deposit)
{
    char amount_text[INPUT_SIZE];
    uint32_t amount = 0;

    vga_write("\n");

    if (is_deposit)
    {
        vga_write("             DEPOSIT\n\n");
    }
    else
    {
        vga_write("            WITHDRAWAL\n\n");
    }

    read_line("Enter amount: ", amount_text, sizeof(amount_text));

    if (!parse_amount(amount_text, &amount))
    {
        vga_write("\nInvalid amount. Please enter a positive number.\n");
        wait_for_enter();
        return;
    }

    BankingResult result;

    if (is_deposit)
    {
        result = banking_deposit(account_number, amount);
    }
    else
    {
        result = banking_withdraw(account_number, amount);
    }

    vga_write("\n");


    if (result == BANKING_SUCCESS)
    {
    Account* account = account_find(account_number);

    if (account != 0)
    {
        history_record(
            account->account_id,
            is_deposit ? HISTORY_DEPOSIT : HISTORY_WITHDRAWAL,
            amount,
            account->balance
        );
    }

    if (is_deposit)

        {
            vga_write("Deposit successful!\n");
        }
        else
        {
            vga_write("Withdrawal successful!\n");
        }

        vga_write("Transaction amount: ");
        print_number(amount);
        vga_write("\n");
    }
    else
    {
        display_banking_error(result);
    }

    wait_for_enter();
}


/* Display the logged-in account's transaction history */
static void display_transaction_history(
    const char* account_number)
{
    vga_clear();

    vga_write("========================================\n");
    vga_write("          TRANSACTION HISTORY\n");
    vga_write("========================================\n\n");

    Account* account = account_find(account_number);

    if (account == 0)
    {
        vga_write("Account not found.\n");
        wait_for_enter();
        return;
    }

    vga_write("Account holder: ");
    vga_write(account->account_name);
    vga_write("\n\n");

    uint32_t count = history_get_count(account->account_id);

    if (count == 0)
    {
        vga_write("No transactions recorded yet.\n");
    }
    else
    {
        vga_write("ID | TYPE | AMOUNT | BALANCE\n");
        vga_write("----------------------------------------\n");

        for (uint32_t i = 0; i < count; i++)
        {
            const TransactionRecord* record =
                history_get(account->account_id, i);

            if (record == 0)
            {
                continue;
            }

            print_number(record->transaction_id);

            if (record->type == HISTORY_DEPOSIT)
            {
                vga_write(" | DEPOSIT  | ");
            }
            else
            {
                vga_write(" | WITHDRAW | ");
            }

            print_number(record->amount);

            vga_write(" | ");

            print_number(record->balance_after);

            vga_write("\n");

            /* Display ten records per page */
            if ((i + 1) % 10 == 0 && i + 1 < count)
            {
                wait_for_enter();
                vga_clear();

                vga_write("TRANSACTION HISTORY (Continued)\n\n");
                vga_write("ID | TYPE | AMOUNT | BALANCE\n");
                vga_write("----------------------------------------\n");
            }
        }

        vga_write("----------------------------------------\n");
    }

    vga_write("\nTotal records: ");
    print_number(count);

    vga_write("\nCurrent balance: ");
    print_number(account->balance);

    vga_write("\n");

    wait_for_enter();
}

/* Run the transaction menu for one logged-in account */
static void account_session(
    const char* account_number,
    const char* account_name)
{
    char choice[INPUT_SIZE];

    while (1)
    {
        display_menu(account_name);

        read_line("Select an option: ", choice, sizeof(choice));

        if (choice[0] == '1' && choice[1] == '\0')
        {
            check_balance(account_number);
        }
        else if (choice[0] == '2' && choice[1] == '\0')
        {
            perform_transaction(account_number, 1);
        }
        else if (choice[0] == '3' && choice[1] == '\0')
        {
            perform_transaction(account_number, 0);
        }
        else if (choice[0] == '4' && choice[1] == '\0')
        {
            vga_write("\nYou have successfully logged out.\n");
            wait_for_enter();
            return;
        }
        else if (choice[0] == '5' && choice[1] == '\0')
        {
            teller_run_demo();
        }
        else if (choice[0] == '6' && choice[1] == '\0')
        {
            display_transaction_history(account_number);
        }
        else
        {
            vga_write("\nInvalid option. Please select 1 to 6.\n");
            wait_for_enter();
        }


    }
}

/* Start the ATM system */
void shell_run(void)
{
    char account_number[INPUT_SIZE];

    while (1)
    {
        display_welcome();

        uint32_t length = read_line(
            "Account Number: ",
            account_number,
            sizeof(account_number)
        );

        if (length != 6)
        {
            vga_write("\nInvalid account number.\n");
            vga_write("Please enter exactly six digits.\n");
            wait_for_enter();
            continue;
        }

        int valid_digits = 1;

        for (uint32_t i = 0; i < length; i++)
        {
            if (account_number[i] < '0' ||
                account_number[i] > '9')
            {
                valid_digits = 0;
                break;
            }
        }

        if (!valid_digits)
        {
            vga_write("\nAccount number must contain digits only.\n");
            wait_for_enter();
            continue;
        }

        Account* account = account_find(account_number);

        if (account == 0)
        {
            vga_write("\nAccount not found.\n");
            wait_for_enter();
            continue;
        }

        account_session(
            account->account_number,
            account->account_name
        );
    }
}
