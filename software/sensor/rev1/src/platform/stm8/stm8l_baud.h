#ifndef STM8L_BAUD_H
#define STM8L_BAUD_H

#include <stdint.h>

uint16_t stm8l_baud_divisor(uint32_t clock_hz, uint32_t baud);

#endif