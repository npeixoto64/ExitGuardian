#ifndef APP_COUNTER_H
#define APP_COUNTER_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t value;
    uint8_t limit;
} Counter;

bool counter_init(Counter *counter, uint8_t limit);
uint8_t counter_advance(Counter *counter);
void counter_reset(Counter *counter);

#endif