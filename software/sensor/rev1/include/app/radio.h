#ifndef APP_RADIO_H
#define APP_RADIO_H

#include "platform/sensor.h"
#include "app/packet.h"

typedef struct {
    uint32_t started;
    uint32_t tx_started;
    uint32_t failure_started;
    uint32_t status_started;
    uint16_t rises;
    uint16_t falls;
    uint8_t transmit[PLATFORM_SPI_CAPACITY];
    uint8_t receive[PLATFORM_SPI_CAPACITY];
    uint8_t packet[SENSOR_PACKET_SIZE];
    uint8_t phase;
    uint8_t operation;
    uint8_t length;
    uint8_t previous;
    bool have_previous;
    bool sending;
    bool transmitting;
    bool recovering;
    bool failed;
    bool asleep;
} Radio;

typedef enum {
    RADIO_IDLE,
    RADIO_WAIT,
    RADIO_POLL
} RadioActivity;

void radio_init(Radio *state, uint32_t now);
bool radio_start(Radio *state, const uint8_t *packet, uint32_t now);
PlatformResult radio_poll(Radio *state, const PlatformInputs *inputs);
RadioActivity radio_activity(const Radio *state);

#endif