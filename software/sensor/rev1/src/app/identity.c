#include "app/identity.h"
#include "platform/sensor.h"

uint32_t identity_crc_update(uint32_t state, uint8_t byte)
{
    uint8_t bit;
    state ^= byte;
    for (bit = 0; bit < 8; ++bit) {
        state = (state >> 1) ^ ((state & 1u) ? 0xedb88320UL : 0UL);
    }
    return state;
}

uint32_t identity_crc32(const uint8_t *bytes, uint8_t length)
{
    uint32_t state = 0xffffffffUL;
    uint8_t index;
    for (index = 0; index < length; ++index) {
        state = identity_crc_update(state, bytes[index]);
    }
    return state ^ 0xffffffffUL;
}

bool identity_boot(uint32_t *identity)
{
    uint32_t state = 0xffffffffUL;
    uint8_t index;
    uint8_t byte;
    if (identity == 0) {
        return false;
    }
    for (index = 0; index < PLATFORM_UID_LENGTH; ++index) {
        if (!platform_uid_read(index, &byte)) {
            return false;
        }
        state = identity_crc_update(state, byte);
    }
    *identity = state ^ 0xffffffffUL;
    return true;
}