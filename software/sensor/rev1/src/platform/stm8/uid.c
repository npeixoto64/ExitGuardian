#include "platform/sensor.h"

bool platform_uid_read(uint8_t index, uint8_t *value)
{
    if (index >= PLATFORM_UID_LENGTH || value == 0) {
        return false;
    }
    *value = *(const volatile uint8_t *)(0x4865u + index);
    return true;
}