
#ifndef TELLER_H
#define TELLER_H

#include <stdint.h>
#include "banking/banking.h"

/* Run the multiple teller demonstration */
void teller_run_demo(void);

/* Execute customer transactions through kernel tasks */
BankingResult teller_balance(
    const char* account_number,
    uint32_t* balance
);

BankingResult teller_deposit(
    const char* account_number,
    uint32_t amount
);

BankingResult teller_withdraw(
    const char* account_number,
    uint32_t amount
);

#endif
