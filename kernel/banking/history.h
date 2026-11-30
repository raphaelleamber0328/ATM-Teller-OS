
#ifndef HISTORY_H
#define HISTORY_H

#include <stdint.h>

#define MAX_HISTORY 20

typedef enum
{
    HISTORY_DEPOSIT,
    HISTORY_WITHDRAWAL
} HistoryType;

typedef struct
{
    uint32_t transaction_id;
    HistoryType type;
    uint32_t amount;
    uint32_t balance_after;
} TransactionRecord;

/* Initialize transaction history */
void history_initialize(void);

/* Record a successful transaction */
void history_record(
    uint32_t account_id,
    HistoryType type,
    uint32_t amount,
    uint32_t balance_after
);

/* Retrieve the number of transaction records */
uint32_t history_get_count(uint32_t account_id);

/* Retrieve an individual transaction */
const TransactionRecord* history_get(
    uint32_t account_id,
    uint32_t index
);

#endif
