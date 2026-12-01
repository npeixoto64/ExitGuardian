#include "platform/sensor.h"

bool platform_spi_start(const uint8_t *transmit, uint8_t *receive,
                        uint8_t length, uint32_t now)
{
    (void)transmit;
    (void)receive;
    (void)length;
    (void)now;
    return false;
}

PlatformResult platform_spi_poll(uint32_t now)
{
    (void)now;
    return PLATFORM_ERROR;
}

void platform_spi_cancel(void)
{
}