
#include <stdint.h>
#include "account.h"

static Account accounts[MAX_ACCOUNTS];
static uint32_t account_count = 0;

static void copy_string(char* destination, const char* source)
{
    uint32_t i = 0;

    while (source[i] != '\0')
    {
        destination[i] = source[i];
        i++;
    }

    destination[i] = '\0';
}

void account_initialize(void)
{
    account_count = 4;

    /* Account 1: Leigh Heyrana */
    accounts[0].account_id = 1;
    copy_string(accounts[0].account_number, "121506");
    copy_string(accounts[0].account_name, "Leigh Heyrana");
    accounts[0].balance = 10000;
    accounts[0].active = 1;

    /* Account 2: Amber Lerio */
    accounts[1].account_id = 2;
    copy_string(accounts[1].account_number, "032806");
    copy_string(accounts[1].account_name, "Amber Lerio");
    accounts[1].balance = 10000;
    accounts[1].active = 1;

    /* Account 3: Jade Gerona */
    accounts[2].account_id = 3;
    copy_string(accounts[2].account_number, "121205");
    copy_string(accounts[2].account_name, "Jade Gerona");
    accounts[2].balance = 10000;
    accounts[2].active = 1;

    /* Account 4: Samantha Tiu */
    accounts[3].account_id = 4;
    copy_string(accounts[3].account_number, "022806");
    copy_string(accounts[3].account_name, "Samantha Tiu");
    accounts[3].balance = 10000;
    accounts[3].active = 1;
}

Account* account_find(const char* account_number)
{
    for (uint32_t i = 0; i < MAX_ACCOUNTS; i++)
    {
        if (accounts[i].active)
        {
            uint32_t j = 0;

            while (accounts[i].account_number[j] == account_number[j] &&
                   accounts[i].account_number[j] != '\0')
            {
                j++;
            }

            if (accounts[i].account_number[j] == '\0' &&
                account_number[j] == '\0')
            {
                return &accounts[i];
            }
        }
    }

    return 0;
}

Account* account_get_by_index(uint32_t index)
{
    if (index >= MAX_ACCOUNTS || !accounts[index].active)
    {
        return 0;
    }

    return &accounts[index];
}

uint32_t account_get_count(void)
{
    return account_count;
}
