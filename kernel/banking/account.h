
#ifndef ACCOUNT_H
#define ACCOUNT_H

#include <stdint.h>

#define MAX_ACCOUNTS 10
#define ACCOUNT_NUMBER_LENGTH 12
#define ACCOUNT_NAME_LENGTH 32

typedef struct
{
    uint32_t account_id;
    char account_number[ACCOUNT_NUMBER_LENGTH];
    char account_name[ACCOUNT_NAME_LENGTH];
    uint32_t balance;
    int active;

} Account;

/* Initialize the banking system */
void account_initialize(void);

/* Retrieve an account using its account number */
Account* account_find(const char* account_number);

/* Retrieve an active account using its index */
Account* account_get_by_index(uint32_t index);

/* Retrieve the total number of active accounts */
uint32_t account_get_count(void);

#endif
