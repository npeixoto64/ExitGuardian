#ifndef PLATFORM_SENSOR_H
#define PLATFORM_SENSOR_H

#include <stdbool.h>
#include <stdint.h>

#define PLATFORM_UID_LENGTH 12u
#define PLATFORM_SPI_CAPACITY 48u

typedef enum {
    PLATFORM_PENDING,
    PLATFORM_DONE,
    PLATFORM_ERROR
} PlatformResult;

typedef struct {
    uint32_t edge_tick;
    uint16_t generation;
    bool high;
} PlatformContact;

typedef struct {
    uint32_t tick;
    PlatformContact reed;
    PlatformContact button;
    uint16_t gdo_rises;
    uint16_t gdo_falls;
    bool gdo_high;
} PlatformInputs;

bool platform_sensor_init(void);
void platform_inputs_snapshot(PlatformInputs *inputs);
void platform_inputs_rearm(PlatformInputs *inputs);
bool platform_sensor_sleep(const PlatformInputs *observed, bool timed);
void platform_led_set(bool enabled);
bool platform_uid_read(uint8_t index, uint8_t *value);
bool platform_battery_start(uint32_t now);
PlatformResult platform_battery_poll(uint32_t now, uint16_t *sample);
void platform_battery_cancel(void);
void platform_radio_reset_pins(bool active);
void platform_radio_select(bool selected);
bool platform_radio_ready(void);
bool platform_spi_start(const uint8_t *transmit, uint8_t *receive,
                        uint8_t length, uint32_t now);
PlatformResult platform_spi_poll(uint32_t now);
void platform_spi_cancel(void);

#endif