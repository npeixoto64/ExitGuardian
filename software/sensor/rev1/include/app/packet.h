#ifndef APP_PACKET_H
#define APP_PACKET_H

#include <stdbool.h>
#include <stdint.h>

#define SENSOR_PACKET_SIZE 5u

typedef enum {
    SENSOR_STATUS = 0,
    SENSOR_PAIR = 1,
    SENSOR_UNPAIR = 2
} SensorCommand;

typedef enum {
    SENSOR_REED_OPEN = 1,
    SENSOR_REED_CLOSED = 2
} SensorReed;

bool packet_encode(uint8_t *packet, uint32_t identity, uint8_t command,
                   uint8_t reed, uint8_t battery);
bool battery_millivolts(uint16_t sample, uint32_t *millivolts);
uint8_t battery_quantize(uint32_t millivolts);

#endif