
#include <stdint.h>

#include "account.h"
#include "banking.h"

/* Retrieve an account balance */
BankingResult banking_balance(
    const char* account_number,
    uint32_t* balance
)
{
    if (balance == 0)
    {
        return BANKING_INVALID_AMOUNT;
    }

    Account* account = account_find(account_number);

    if (account == 0)
    {
        return BANKING_ACCOUNT_NOT_FOUND;
    }

    *balance = account->balance;

    return BANKING_SUCCESS;
}

/* Deposit money into an account */
BankingResult banking_deposit(
    const char* account_number,
    uint32_t amount
)
{
    if (amount == 0)
    {
        return BANKING_INVALID_AMOUNT;
    }

    Account* account = account_find(account_number);

    if (account == 0)
    {
        return BANKING_ACCOUNT_NOT_FOUND;
    }

    if (UINT32_MAX - account->balance < amount)
    {
        return BANKING_BALANCE_OVERFLOW;
    }

    account->balance += amount;

    return BANKING_SUCCESS;
}

/* Withdraw money from an account */
BankingResult banking_withdraw(
    const char* account_number,
    uint32_t amount
)
{
    if (amount == 0)
    {
        return BANKING_INVALID_AMOUNT;
    }

    Account* account = account_find(account_number);

    if (account == 0)
    {
        return BANKING_ACCOUNT_NOT_FOUND;
    }

    if (amount > account->balance)
    {
        return BANKING_INSUFFICIENT_FUNDS;
    }

    account->balance -= amount;

    return BANKING_SUCCESS;
}
