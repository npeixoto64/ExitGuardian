#include "platform/sensor.h"

static bool active;

void platform_battery_cancel(void)
{
    active = false;
}

bool platform_battery_start(uint32_t now)
{
    (void)now;
    if (active) {
        return false;
    }
    active = true;
    return true;
}

PlatformResult platform_battery_poll(uint32_t now, uint16_t *sample)
{
    (void)now;
    if (!active || sample == 0) {
        platform_battery_cancel();
        return PLATFORM_ERROR;
    }
    *sample = 1671u;
    platform_battery_cancel();
    return PLATFORM_DONE;
}