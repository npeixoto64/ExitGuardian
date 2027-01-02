#include "fake_sensor.h"
#include <string.h>

FakeSensor fake_sensor;

static void record(FakeSensorAction action)
{
    if (fake_sensor.trace_count < sizeof(fake_sensor.trace) / sizeof(fake_sensor.trace[0])) {
        fake_sensor.trace[fake_sensor.trace_count].action = action;
        fake_sensor.trace[fake_sensor.trace_count].tick = fake_sensor.inputs.tick;
        ++fake_sensor.trace_count;
    } else {
        fake_sensor.trace_overflow = true;
    }
}

void fake_sensor_reset(void)
{
    memset(&fake_sensor, 0, sizeof(fake_sensor));
    fake_sensor.inputs.reed.high = true;
    fake_sensor.inputs.button.high = true;
    fake_sensor.ready = true;
    fake_sensor.battery_result = PLATFORM_PENDING;
    fake_sensor.spi_result = PLATFORM_PENDING;
}

void fake_sensor_contact(bool reed, bool high)
{
    PlatformContact *contact = reed ? &fake_sensor.inputs.reed : &fake_sensor.inputs.button;
    contact->high = high;
    contact->edge_tick = fake_sensor.inputs.tick;
    ++contact->generation;
}

void fake_sensor_gdo(bool high)
{
    fake_sensor.inputs.gdo_high = high;
    if (high) {
        ++fake_sensor.inputs.gdo_rises;
    } else {
        ++fake_sensor.inputs.gdo_falls;
    }
}

bool platform_sensor_init(void)
{
    return true;
}

void platform_inputs_snapshot(PlatformInputs *inputs)
{
    *inputs = fake_sensor.inputs;
}

void platform_inputs_rearm(PlatformInputs *inputs)
{
    *inputs = fake_sensor.inputs;
    record(FAKE_REARM);
    if (fake_sensor.rearm_hook != NULL) {
        fake_sensor.rearm_hook();
    }
}

bool platform_sensor_sleep(const PlatformInputs *observed, bool timed)
{
    if (fake_sensor.sleep_hook != NULL) {
        fake_sensor.sleep_hook();
    }
    if (observed->reed.generation != fake_sensor.inputs.reed.generation ||
        observed->button.generation != fake_sensor.inputs.button.generation ||
        observed->gdo_rises != fake_sensor.inputs.gdo_rises ||
        observed->gdo_falls != fake_sensor.inputs.gdo_falls ||
        (timed && observed->tick != fake_sensor.inputs.tick)) {
        return false;
    }
    record(timed ? FAKE_WAIT : FAKE_HALT);
    return true;
}

void platform_led_set(bool enabled)
{
    fake_sensor.led = enabled;
    record(enabled ? FAKE_LED_ON : FAKE_LED_OFF);
}

bool platform_uid_read(uint8_t index, uint8_t *value)
{
    if (index >= PLATFORM_UID_LENGTH || value == NULL) {
        return false;
    }
    ++fake_sensor.uid_reads[index];
    if (fake_sensor.uid_read_count < PLATFORM_UID_LENGTH) {
        fake_sensor.uid_sequence[fake_sensor.uid_read_count] = index;
    }
    ++fake_sensor.uid_read_count;
    *value = fake_sensor.uid[index];
    return true;
}

bool platform_battery_start(uint32_t now)
{
    if (fake_sensor.battery_active) {
        return false;
    }
    fake_sensor.battery_active = true;
    fake_sensor.battery_started = now;
    record(FAKE_BATTERY_START);
    return true;
}

PlatformResult platform_battery_poll(uint32_t now, uint16_t *sample)
{
    (void)now;
    record(FAKE_BATTERY_POLL);
    if (!fake_sensor.battery_active || sample == NULL) {
        return PLATFORM_ERROR;
    }
    if (fake_sensor.battery_result != PLATFORM_PENDING) {
        fake_sensor.battery_active = false;
        if (fake_sensor.battery_result == PLATFORM_DONE) {
            *sample = fake_sensor.battery_sample;
        }
    }
    return fake_sensor.battery_result;
}

void platform_battery_cancel(void)
{
    fake_sensor.battery_active = false;
    record(FAKE_BATTERY_CANCEL);
}

void platform_radio_reset_pins(bool active)
{
    fake_sensor.reset_pins = active;
}

void platform_radio_select(bool selected)
{
    fake_sensor.selected = selected;
    record(selected ? FAKE_SELECT : FAKE_DESELECT);
}

bool platform_radio_ready(void)
{
    return fake_sensor.ready;
}

bool platform_spi_start(const uint8_t *transmit, uint8_t *receive,
                        uint8_t length, uint32_t now)
{
    if (fake_sensor.spi_active || transmit == NULL || receive == NULL ||
        length == 0 || length > PLATFORM_SPI_CAPACITY) {
        return false;
    }
    memcpy(fake_sensor.spi_transmit, transmit, length);
    fake_sensor.spi_receive = receive;
    fake_sensor.spi_length = length;
    fake_sensor.spi_started = now;
    fake_sensor.spi_active = true;
    record(FAKE_SPI_START);
    return true;
}

PlatformResult platform_spi_poll(uint32_t now)
{
    (void)now;
    record(FAKE_SPI_POLL);
    if (!fake_sensor.spi_active) {
        return PLATFORM_ERROR;
    }
    if (fake_sensor.spi_result != PLATFORM_PENDING) {
        fake_sensor.spi_active = false;
        if (fake_sensor.spi_result == PLATFORM_DONE) {
            memcpy(fake_sensor.spi_receive, fake_sensor.spi_reply, fake_sensor.spi_length);
        }
    }
    return fake_sensor.spi_result;
}

void platform_spi_cancel(void)
{
    fake_sensor.spi_active = false;
    fake_sensor.spi_receive = NULL;
    record(FAKE_SPI_CANCEL);
}