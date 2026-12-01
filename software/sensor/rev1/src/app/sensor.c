#include "app/sensor.h"

static void rearm(Sensor *state)
{
    PlatformInputs inputs;
    platform_inputs_rearm(&inputs);
    input_debounce_init(&state->reed, &inputs.reed);
    input_debounce_init(&state->button, &inputs.button);
    button_init(&state->gesture, !inputs.button.high);
    state->phase = SENSOR_IDLE;
}

void sensor_init(Sensor *state, uint32_t identity, uint32_t now)
{
    state->identity = identity;
    state->started = now;
    state->phase = SENSOR_STARTUP;
    state->led = true;
    platform_led_set(true);
}

SensorAction sensor_poll(Sensor *state, const PlatformInputs *inputs, bool radio_finished)
{
    uint32_t now = inputs->tick;
    uint32_t elapsed = (uint32_t)(now - state->started);
    if (state->phase == SENSOR_STARTUP || state->phase == SENSOR_TRANSMITTING) {
        uint16_t duration = state->phase == SENSOR_STARTUP ? 1000u : 200u;
        if (state->led && elapsed >= duration) {
            state->led = false;
            platform_led_set(false);
        }
        if (!state->led && radio_finished) {
            rearm(state);
        }
    } else if (state->phase == SENSOR_BATTERY) {
        uint16_t sample;
        uint32_t millivolts;
        PlatformResult result = platform_battery_poll(now, &sample);
        if (elapsed > 10UL || (result == PLATFORM_PENDING && elapsed >= 10UL)) {
            result = PLATFORM_ERROR;
        }
        if (result == PLATFORM_PENDING) {
            return SENSOR_NO_ACTION;
        }
        platform_battery_cancel();
        if (result == PLATFORM_ERROR || !battery_millivolts(sample, &millivolts) ||
            !packet_encode(state->packet, state->identity, state->command,
                           state->event_reed, battery_quantize(millivolts))) {
            rearm(state);
            return SENSOR_BATTERY_ERROR;
        }
        state->started = now;
        state->phase = SENSOR_TRANSMITTING;
        state->led = true;
        platform_led_set(true);
        return SENSOR_SEND_PACKET;
    } else {
        bool reed_changed = input_debounce_poll(&state->reed, &inputs->reed, now);
        bool button_changed = input_debounce_poll(&state->button, &inputs->button, now);
        ButtonEvent event = button_poll(&state->gesture, &state->button, button_changed, now);
        if (event != BUTTON_NONE || reed_changed) {
            state->event_reed = state->reed.stable_high ? SENSOR_REED_OPEN : SENSOR_REED_CLOSED;
            state->command = event == BUTTON_DOUBLE ? SENSOR_PAIR :
                             (event == BUTTON_LONG ? SENSOR_UNPAIR : SENSOR_STATUS);
            state->cause = event != BUTTON_NONE ? (uint8_t)(SENSOR_SINGLE_EVENT + event - BUTTON_SINGLE) :
                           (state->reed.stable_high ? SENSOR_REED_OPEN_EVENT : SENSOR_REED_CLOSED_EVENT);
            state->phase = SENSOR_BATTERY;
            state->started = now;
            if (!platform_battery_start(now)) {
                platform_battery_cancel();
                rearm(state);
                return SENSOR_BATTERY_ERROR;
            }
        }
    }
    return SENSOR_NO_ACTION;
}

bool sensor_timed(const Sensor *state)
{
    return state->phase != SENSOR_IDLE || state->reed.pending || state->button.pending ||
           button_pending(&state->gesture);
}