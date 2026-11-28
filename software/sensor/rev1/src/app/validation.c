#include "app/validation.h"
#include "app/counter.h"
#include <stddef.h>

static const char command[] = "RUN:SVT-001";

void validation_init(Validation *state)
{
    state->matched = 0;
    state->discarding = false;
    state->carriage_return = false;
}

void validation_invalidate(Validation *state)
{
    state->discarding = true;
}

bool validation_smoke_test(void)
{
    Counter counter;
    if (!counter_init(&counter, 2) || counter.value != 0 ||
        counter_advance(&counter) != 1 || counter_advance(&counter) != 2 ||
        counter_advance(&counter) != 2) {
        return false;
    }
    counter_reset(&counter);
    return counter.value == 0 && counter_advance(&counter) == 1;
}

const char *validation_feed(Validation *state, uint8_t byte)
{
    if (byte == '\n') {
        bool complete = !state->discarding && state->matched == sizeof(command) - 1;
        validation_init(state);
        if (complete) {
            return validation_smoke_test() ? "TEST:SVT-001:PASS\n" : "TEST:SVT-001:FAIL:counter\n";
        }
        return NULL;
    }
    if (!state->discarding) {
        if (byte == '\r' && state->matched == sizeof(command) - 1 && !state->carriage_return) {
            state->carriage_return = true;
        } else if (state->carriage_return || state->matched == sizeof(command) - 1 ||
                   byte != (uint8_t)command[state->matched]) {
            validation_invalidate(state);
        } else {
            ++state->matched;
        }
    }
    return NULL;
}