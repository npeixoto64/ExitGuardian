#include "app/packet.h"

bool packet_encode(uint8_t *packet, uint32_t identity, uint8_t command,
                   uint8_t reed, uint8_t battery)
{
    if (packet == 0 || command > SENSOR_UNPAIR ||
        (reed != SENSOR_REED_OPEN && reed != SENSOR_REED_CLOSED) || battery > 15) {
        return false;
    }
    packet[0] = (uint8_t)(identity >> 24);
    packet[1] = (uint8_t)(identity >> 16);
    packet[2] = (uint8_t)(identity >> 8);
    packet[3] = (uint8_t)identity;
    packet[4] = (uint8_t)((command << 6) | (reed << 4) | battery);
    return true;
}

bool battery_millivolts(uint16_t sample, uint32_t *millivolts)
{
    if (sample == 0 || sample > 4095 || millivolts == 0) {
        return false;
    }
    *millivolts = (1224UL * 4095UL) / sample;
    return true;
}

uint8_t battery_quantize(uint32_t millivolts)
{
    if (millivolts <= 1800) {
        return 0;
    }
    if (millivolts >= 3300) {
        return 15;
    }
    return (uint8_t)(((uint16_t)millivolts - 1750u) / 100u);
}