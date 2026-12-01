#ifndef APP_INPUTS_H
#define APP_INPUTS_H

#include "platform/sensor.h"

#define INPUT_DEBOUNCE_MS 20UL

typedef struct {
    PlatformContact observed;
    uint32_t accepted_tick;
    bool stable_high;
    bool pending;
} InputDebounce;

void input_debounce_init(InputDebounce *state, const PlatformContact *contact);
bool input_debounce_poll(InputDebounce *state, const PlatformContact *contact, uint32_t now);

typedef enum {
    BUTTON_NONE,
    BUTTON_SINGLE,
    BUTTON_DOUBLE,
    BUTTON_LONG
} ButtonEvent;

typedef enum {
    BUTTON_IDLE,
    BUTTON_FIRST_DOWN,
    BUTTON_WAIT_SECOND,
    BUTTON_SECOND_DOWN,
    BUTTON_WAIT_RELEASE
} ButtonPhase;

typedef struct {
    uint32_t reference_tick;
    uint8_t phase;
} ButtonGesture;

void button_init(ButtonGesture *state, bool pressed);
ButtonEvent button_poll(ButtonGesture *state, const InputDebounce *button,
                        bool changed, uint32_t now);
bool button_pending(const ButtonGesture *state);

#endif