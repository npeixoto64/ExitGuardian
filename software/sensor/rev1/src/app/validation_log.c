#include "app/validation_log.h"
#include "app/packet.h"
#include "platform/uart.h"
#include <stddef.h>

#define LOG_FIXED_LENGTH (7u + 2u * SENSOR_PACKET_SIZE + 7u + 1u)

static char *put(char *out, const char *text)
{
    while (*text != '\0') {
        *out++ = *text++;
    }
    return out;
}

static char hex_digit(uint8_t value)
{
    return (char)(value + (value < 10u ? '0' : 'A' - 10));
}

/* Cause index follows SensorCause: reed open/closed, single, double, long. */
size_t validation_log_format(char *buffer, size_t capacity, const uint8_t *packet, uint8_t cause)
{
    static const char names[] = "REED_OPEN\0REED_CLOSED\0SINGLE_PRESS\0DOUBLE_PRESS\0LONG_PRESS";
    const char *name = names;
    size_t length = 0;
    uint8_t index;
    char *out;
    if (buffer == NULL || packet == NULL || cause > 4) {
        return 0;
    }
    while (cause-- != 0) {
        while (*name++ != '\0') {
        }
    }
    while (name[length] != '\0') {
        ++length;
    }
    length += LOG_FIXED_LENGTH;
    if (capacity <= length) {
        return 0;
    }
    out = put(buffer, "LOG:TX:");
    for (index = 0; index < SENSOR_PACKET_SIZE; ++index) {
        *out++ = hex_digit(packet[index] >> 4);
        *out++ = hex_digit(packet[index] & 15u);
    }
    out = put(put(out, ":EVENT="), name);
    *out++ = '\n';
    *out = '\0';
    return length;
}

bool validation_log_emit(const uint8_t *packet, uint8_t cause)
{
    char line[VALIDATION_LOG_CAPACITY];
    return validation_log_format(line, sizeof(line), packet, cause) != 0 && platform_uart_write(line);
}
