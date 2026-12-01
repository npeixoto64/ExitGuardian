#include "app/inputs.h"

void input_debounce_init(InputDebounce *state, const PlatformContact *contact)
{
    state->observed = *contact;
    state->accepted_tick = contact->edge_tick;
    state->stable_high = contact->high;
    state->pending = false;
}

bool input_debounce_poll(InputDebounce *state, const PlatformContact *contact, uint32_t now)
{
    if (contact->generation != state->observed.generation ||
        contact->high != state->observed.high) {
        state->observed = *contact;
        state->pending = true;
    }
    if (state->pending && (uint32_t)(now - state->observed.edge_tick) >= INPUT_DEBOUNCE_MS) {
        state->pending = false;
        if (state->stable_high != state->observed.high) {
            state->stable_high = state->observed.high;
            state->accepted_tick = state->observed.edge_tick + INPUT_DEBOUNCE_MS;
            return true;
        }
    }
    return false;
}

void button_init(ButtonGesture *state, bool pressed)
{
    state->reference_tick = 0;
    state->phase = pressed ? BUTTON_WAIT_RELEASE : BUTTON_IDLE;
}

ButtonEvent button_poll(ButtonGesture *state, const InputDebounce *button,
                        bool changed, uint32_t now)
{
    uint32_t edge_elapsed = (uint32_t)(button->accepted_tick - state->reference_tick);
    if (state->phase == BUTTON_WAIT_RELEASE) {
        if (button->stable_high) {
            state->phase = BUTTON_IDLE;
        }
        return BUTTON_NONE;
    }
    if (state->phase == BUTTON_IDLE) {
        if (changed && !button->stable_high) {
            state->reference_tick = button->accepted_tick;
            state->phase = BUTTON_FIRST_DOWN;
        }
        return BUTTON_NONE;
    }
    if (state->phase == BUTTON_WAIT_SECOND) {
        if (changed && !button->stable_high &&
            edge_elapsed <= 400UL) {
            state->reference_tick = button->accepted_tick;
            state->phase = BUTTON_SECOND_DOWN;
        } else if ((uint32_t)(now - state->reference_tick) >= 400UL) {
            state->phase = button->stable_high ? BUTTON_IDLE : BUTTON_WAIT_RELEASE;
            return BUTTON_SINGLE;
        }
        return BUTTON_NONE;
    }
    if (changed && button->stable_high) {
        bool second = state->phase == BUTTON_SECOND_DOWN;
        bool long_hold = edge_elapsed >= 2000UL;
        state->reference_tick = button->accepted_tick;
        state->phase = (second || long_hold) ? BUTTON_IDLE : BUTTON_WAIT_SECOND;
        return long_hold ? BUTTON_LONG : (second ? BUTTON_DOUBLE : BUTTON_NONE);
    }
    if ((uint32_t)(now - state->reference_tick) >= 2000UL) {
        state->phase = BUTTON_WAIT_RELEASE;
        return BUTTON_LONG;
    }
    return BUTTON_NONE;
}

bool button_pending(const ButtonGesture *state)
{
    return state->phase == BUTTON_FIRST_DOWN || state->phase == BUTTON_WAIT_SECOND ||
           state->phase == BUTTON_SECOND_DOWN;
}