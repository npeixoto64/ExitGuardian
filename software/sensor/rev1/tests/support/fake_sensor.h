#ifndef FAKE_SENSOR_H
#define FAKE_SENSOR_H

#include <stddef.h>
#include "platform/sensor.h"

typedef enum {
    FAKE_LED_OFF, FAKE_LED_ON, FAKE_BATTERY_START, FAKE_BATTERY_POLL,
    FAKE_BATTERY_CANCEL, FAKE_SELECT, FAKE_DESELECT, FAKE_SPI_START,
    FAKE_SPI_POLL, FAKE_SPI_CANCEL, FAKE_REARM, FAKE_WAIT, FAKE_HALT
} FakeSensorAction;

typedef struct {
    FakeSensorAction action;
    uint32_t tick;
} FakeSensorTrace;

typedef struct {
    PlatformInputs inputs;
    uint8_t uid[PLATFORM_UID_LENGTH];
    uint8_t uid_reads[PLATFORM_UID_LENGTH];
    uint8_t uid_sequence[PLATFORM_UID_LENGTH];
    uint16_t uid_read_count;
    bool led;
    bool selected;
    bool reset_pins;
    bool ready;
    bool battery_active;
    bool spi_active;
    PlatformResult battery_result;
    PlatformResult spi_result;
    uint16_t battery_sample;
    uint8_t spi_transmit[PLATFORM_SPI_CAPACITY];
    uint8_t spi_reply[PLATFORM_SPI_CAPACITY];
    uint8_t spi_length;
    uint8_t *spi_receive;
    uint32_t battery_started;
    uint32_t spi_started;
    FakeSensorTrace trace[128];
    size_t trace_count;
    bool trace_overflow;
    void (*sleep_hook)(void);
    void (*rearm_hook)(void);
} FakeSensor;

extern FakeSensor fake_sensor;
void fake_sensor_reset(void);
void fake_sensor_contact(bool reed, bool high);
void fake_sensor_gdo(bool high);

#endif