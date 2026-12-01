#ifndef APP_SENSOR_H
#define APP_SENSOR_H

#include "app/inputs.h"
#include "app/packet.h"

typedef enum {
    SENSOR_STARTUP,
    SENSOR_IDLE,
    SENSOR_BATTERY,
    SENSOR_TRANSMITTING
} SensorPhase;

typedef enum {
    SENSOR_NO_ACTION,
    SENSOR_SEND_PACKET,
    SENSOR_BATTERY_ERROR
} SensorAction;

typedef enum {
    SENSOR_REED_OPEN_EVENT,
    SENSOR_REED_CLOSED_EVENT,
    SENSOR_SINGLE_EVENT,
    SENSOR_DOUBLE_EVENT,
    SENSOR_LONG_EVENT
} SensorCause;

typedef struct {
    InputDebounce reed;
    InputDebounce button;
    ButtonGesture gesture;
    uint32_t identity;
    uint32_t started;
    uint8_t packet[SENSOR_PACKET_SIZE];
    uint8_t phase;
    uint8_t cause;
    uint8_t command;
    uint8_t event_reed;
    bool led;
} Sensor;

void sensor_init(Sensor *state, uint32_t identity, uint32_t now);
SensorAction sensor_poll(Sensor *state, const PlatformInputs *inputs, bool radio_finished);
bool sensor_timed(const Sensor *state);

#endif