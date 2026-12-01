#ifndef APP_VALIDATION_LOG_H
#define APP_VALIDATION_LOG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define VALIDATION_LOG_CAPACITY 40u

/* Writes LOG:TX:<10 hex>:EVENT=<cause>LF plus NUL; returns the length without NUL, or 0. */
size_t validation_log_format(char *buffer, size_t capacity, const uint8_t *packet, uint8_t cause);
bool validation_log_emit(const uint8_t *packet, uint8_t cause);

#endif
