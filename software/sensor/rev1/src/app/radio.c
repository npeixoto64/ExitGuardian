#include "app/radio.h"
#include <string.h>

enum {
    RESET_LOW,
    RESET_HIGH,
    IO_READY,
    IO_TRANSFER,
    RESET_WAIT,
    TX_WAIT,
    FINISHED
};

enum {
    RESET,
    CONFIGURE,
    CONFIGURE_TESTS,
    RESTORE_TESTS,
    VERIFY_CONFIG,
    POWER,
    VERIFY_POWER,
    WAKE,
    FIFO,
    START_TX,
    READ_STATE,
    READ_BYTES,
    SLEEP
};

static const uint8_t commands[][2] = {
    {0x30, 1},
    {0x40, 42},
    {0x6c, 4},
    {0x6c, 4},
    {0xc0, 48},
    {0x3e, 2},
    {0xbe, 2},
    {0x3d, 1},
    {0x7f, SENSOR_PACKET_SIZE + 1},
    {0x35, 1},
    {0xf5, 2},
    {0xfa, 2},
    {0x39, 1}
};

static const uint8_t configuration[] = {
    0x2e, 0x2e, 0x06, 0x47, 0xd3, 0x91, 0x05, 0x00,
    0x44, 0x00, 0x00, 0x06, 0x00, 0x21, 0x67, 0x62,
    0xc5, 0x93, 0x13, 0xc2, 0xf8, 0x35, 0x07, 0x00,
    0x18, 0x16, 0x6c, 0x43, 0x40, 0x91, 0x87, 0x6b,
    0xfb, 0x56, 0x10, 0xe9, 0x2a, 0x00, 0x1f, 0x41,
    0x00, 0x59, 0x7f, 0x3f, 0x81, 0x35, 0x09
};

static void reset_begin(Radio *state, uint32_t now)
{
    state->started = now;
    state->phase = RESET_LOW;
    state->asleep = false;
    state->transmitting = false;
    platform_spi_cancel();
    platform_radio_reset_pins(true);
    platform_radio_select(true);
}

static void finish(Radio *state)
{
    platform_spi_cancel();
    platform_radio_select(false);
    platform_radio_reset_pins(false);
    state->sending = false;
    state->transmitting = false;
    state->recovering = false;
    state->phase = FINISHED;
}

static void fail(Radio *state, uint32_t now)
{
    state->failed = true;
    state->sending = false;
    if (!state->recovering) {
        state->failure_started = now;
        state->recovering = true;
    }
    reset_begin(state, now);
}

static void command(Radio *state, uint8_t operation, uint32_t now)
{
    state->operation = operation;
    state->length = commands[operation][1];
    memset(state->transmit, 0, sizeof(state->transmit));
    state->transmit[0] = commands[operation][0];
    switch (operation) {
    case CONFIGURE:
        memcpy(state->transmit + 1, configuration, 41);
        break;
    case CONFIGURE_TESTS:
    case RESTORE_TESTS:
        memcpy(state->transmit + 1, configuration + 44, 3);
        break;
    case POWER:
        state->transmit[1] = 0x50;
        break;
    case FIFO:
        memcpy(state->transmit + 1, state->packet, SENSOR_PACKET_SIZE);
        break;
    default: break;
    }
    state->started = now;
    state->phase = IO_READY;
    platform_radio_select(true);
}

static void check_idle(Radio *state, uint32_t now)
{
    state->status_started = now;
    state->have_previous = false;
    command(state, READ_STATE, now);
}

RadioActivity radio_activity(const Radio *state)
{
    if (state->phase == FINISHED) {
        return RADIO_IDLE;
    }
    return state->phase >= IO_READY && state->phase <= RESET_WAIT ? RADIO_POLL : RADIO_WAIT;
}

void radio_init(Radio *state, uint32_t now)
{
    memset(state, 0, sizeof(*state));
    reset_begin(state, now);
}

bool radio_start(Radio *state, const uint8_t *packet, uint32_t now)
{
    if (state->phase != FINISHED || packet == NULL) {
        return false;
    }
    memcpy(state->packet, packet, SENSOR_PACKET_SIZE);
    state->sending = true;
    state->failed = false;
    if (state->asleep) {
        state->asleep = false;
        command(state, WAKE, now);
    } else {
        reset_begin(state, now);
    }
    return true;
}

static void transferred(Radio *state, uint32_t now)
{
    uint8_t value;
    uint8_t next;
    if (state->operation == RESET) {
        state->phase = RESET_WAIT;
        state->started = now;
        return;
    }
    platform_radio_select(false);
    switch (state->operation) {
    case CONFIGURE: next = CONFIGURE_TESTS; break;
    case CONFIGURE_TESTS: next = VERIFY_CONFIG; break;
    case RESTORE_TESTS: check_idle(state, now); return;
    case VERIFY_CONFIG:
        if (memcmp(configuration, state->receive + 1, sizeof(configuration)) != 0) {
            fail(state, now);
            return;
        }
        next = POWER;
        break;
    case POWER: next = VERIFY_POWER; break;
    case VERIFY_POWER:
        if (state->receive[1] != 0x50) {
            fail(state, now);
            return;
        }
        check_idle(state, now);
        return;
    case WAKE: next = RESTORE_TESTS; break;
    case FIFO: next = START_TX; break;
    case START_TX: state->phase = TX_WAIT; return;
    case READ_STATE:
    case READ_BYTES:
        value = state->receive[1];
        if (state->operation == READ_STATE) {
            value &= 0x1f;
        }
        if (state->have_previous && value == state->previous) {
            if ((state->operation == READ_STATE && value == 0x16) ||
                (state->operation == READ_BYTES && value != 0)) {
                fail(state, now);
                return;
            }
            if (state->operation == READ_BYTES) {
                state->transmitting = false;
                next = state->sending ? FIFO : SLEEP;
                break;
            }
            if (value == 1) {
                state->have_previous = false;
                next = READ_BYTES;
                break;
            }
        }
        state->previous = value;
        state->have_previous = true;
        next = state->operation;
        break;
    default:
        state->asleep = true;
        finish(state);
        return;
    }
    command(state, next, now);
}

PlatformResult radio_poll(Radio *state, const PlatformInputs *inputs)
{
    uint32_t now = inputs->tick;
    uint32_t elapsed = (uint32_t)(now - state->started);
    uint32_t tx_elapsed = (uint32_t)(now - state->tx_started);
    PlatformResult result;
    if (state->phase == FINISHED) {
        return state->failed ? PLATFORM_ERROR : PLATFORM_DONE;
    }
    if (state->recovering && (uint32_t)(now - state->failure_started) >= 100UL) {
        finish(state);
        return PLATFORM_ERROR;
    }
    if (state->transmitting && tx_elapsed > 300UL) {
        goto failed;
    } else if (state->phase == RESET_LOW && elapsed >= 2UL) {
        platform_radio_select(false);
        state->phase = RESET_HIGH;
        state->started = now;
    } else if (state->phase == RESET_HIGH && elapsed >= 2UL) {
        command(state, RESET, now);
    } else if (state->phase == IO_READY || state->phase == RESET_WAIT) {
        if (elapsed <= 10UL && platform_radio_ready()) {
            if (state->phase == RESET_WAIT) {
                platform_radio_select(false);
                command(state, CONFIGURE, now);
            } else {
                if (state->operation == RESET) {
                    platform_radio_reset_pins(false);
                }
                if (state->operation == START_TX) {
                    if (inputs->gdo_high) {
                        goto failed;
                    }
                    state->rises = inputs->gdo_rises;
                    state->falls = inputs->gdo_falls;
                    state->tx_started = now;
                    tx_elapsed = 0;
                    state->transmitting = true;
                    state->sending = false;
                }
                if (!platform_spi_start(state->transmit, state->receive, state->length, now)) {
                    goto failed;
                } else {
                    state->phase = IO_TRANSFER;
                    state->started = now;
                }
            }
        } else if (elapsed >= 10UL) {
            goto failed;
        }
    } else if (state->phase == IO_TRANSFER) {
        result = platform_spi_poll(now);
        if (elapsed > 10UL || result == PLATFORM_ERROR ||
            (elapsed >= 10UL && result == PLATFORM_PENDING)) {
            goto failed;
        } else if (result == PLATFORM_DONE) {
            transferred(state, now);
        }
    } else if (state->phase == TX_WAIT && !inputs->gdo_high &&
               inputs->gdo_rises != state->rises && inputs->gdo_falls != state->falls) {
        check_idle(state, now);
    }
    if (state->transmitting && tx_elapsed >= 300UL) {
        goto failed;
    } else if (!state->transmitting && !state->recovering &&
               (state->phase == IO_READY || state->phase == IO_TRANSFER) &&
               (state->operation == READ_STATE || state->operation == READ_BYTES) &&
               (uint32_t)(now - state->status_started) >= 10UL) {
         goto failed;
    }
    if (state->phase == FINISHED) {
        return state->failed ? PLATFORM_ERROR : PLATFORM_DONE;
    }
    return PLATFORM_PENDING;

failed:
    fail(state, now);
    return PLATFORM_PENDING;
}