
#include "history.h"
#include "account.h"

/* Separate transaction history for every account */
static TransactionRecord records[MAX_ACCOUNTS][MAX_HISTORY];

static uint32_t record_counts[MAX_ACCOUNTS];

static uint32_t next_transaction_id = 1;

/* Initialize all transaction histories */
void history_initialize(void)
{
    next_transaction_id = 1;

    for (uint32_t i = 0; i < MAX_ACCOUNTS; i++)
    {
        record_counts[i] = 0;
    }
}

/* Record a successful transaction */
void history_record(
    uint32_t account_id,
    HistoryType type,
    uint32_t amount,
    uint32_t balance_after)
{
    if (account_id == 0 || account_id > MAX_ACCOUNTS)
    {
        return;
    }

    uint32_t account_index = account_id - 1;

    /* Remove the oldest record when history is full */
    if (record_counts[account_index] >= MAX_HISTORY)
    {
        for (uint32_t i = 1; i < MAX_HISTORY; i++)
        {
            records[account_index][i - 1] =
                records[account_index][i];
        }

        record_counts[account_index] = MAX_HISTORY - 1;
    }

    uint32_t index = record_counts[account_index];

    TransactionRecord* record =
        &records[account_index][index];

    record->transaction_id = next_transaction_id++;
    record->type = type;
    record->amount = amount;
    record->balance_after = balance_after;

    record_counts[account_index]++;
}

/* Retrieve the number of records for an account */
uint32_t history_get_count(uint32_t account_id)
{
    if (account_id == 0 || account_id > MAX_ACCOUNTS)
    {
        return 0;
    }

    return record_counts[account_id - 1];
}

/* Retrieve a specific transaction record */
const TransactionRecord* history_get(
    uint32_t account_id,
    uint32_t index)
{
    if (account_id == 0 || account_id > MAX_ACCOUNTS)
    {
        return 0;
    }

    uint32_t account_index = account_id - 1;

    if (index >= record_counts[account_index])
    {
        return 0;
    }

    return &records[account_index][index];
}
