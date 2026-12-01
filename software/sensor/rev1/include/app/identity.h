#ifndef APP_IDENTITY_H
#define APP_IDENTITY_H

#include <stdbool.h>
#include <stdint.h>

uint32_t identity_crc_update(uint32_t state, uint8_t byte);
uint32_t identity_crc32(const uint8_t *bytes, uint8_t length);
bool identity_boot(uint32_t *identity);

#endif