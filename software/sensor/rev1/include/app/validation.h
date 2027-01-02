#ifndef APP_VALIDATION_H
#define APP_VALIDATION_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t matched;
    bool discarding;
    bool carriage_return;
} Validation;

void validation_init(Validation *state);
void validation_invalidate(Validation *state);
const char *validation_feed(Validation *state, uint8_t byte);
bool validation_smoke_test(void);

#endif