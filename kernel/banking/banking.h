
#ifndef BANKING_H
#define BANKING_H

#include <stdint.h>

typedef enum
{
    BANKING_SUCCESS,
    BANKING_ACCOUNT_NOT_FOUND,
    BANKING_INVALID_AMOUNT,
    BANKING_INSUFFICIENT_FUNDS,
    BANKING_BALANCE_OVERFLOW,
    BANKING_SYSTEM_ERROR
} BankingResult;

/* Check an account's balance */
BankingResult banking_balance(
    const char* account_number,
    uint32_t* balance
);

/* Deposit money into an account */
BankingResult banking_deposit(
    const char* account_number,
    uint32_t amount
);

/* Withdraw money from an account */
BankingResult banking_withdraw(
    const char* account_number,
    uint32_t amount
);

#endif
