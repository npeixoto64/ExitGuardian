#include "stm8l_baud.h"

uint16_t stm8l_baud_divisor(uint32_t clock_hz, uint32_t baud)
{
    uint32_t quotient;
    uint32_t remainder;
    if (clock_hz == 0 || baud == 0) {
        return 0;
    }
    quotient = clock_hz / baud;
    if (quotient > 65535UL) {
        return 0;
    }
    remainder = clock_hz % baud;
    if (remainder >= baud - remainder) {
        quotient++;
    }
    if (quotient < 16 || quotient > 65535UL) {
        return 0;
    }
    return (uint16_t)quotient;
}