#include "app/counter.h"

bool counter_init(Counter *counter, uint8_t limit)
{
    if (limit == 0) {
        return false;
    }
    counter->value = 0;
    counter->limit = limit;
    return true;
}

uint8_t counter_advance(Counter *counter)
{
    if (counter->value < counter->limit) {
        ++counter->value;
    }
    return counter->value;
}

void counter_reset(Counter *counter)
{
    counter->value = 0;
}