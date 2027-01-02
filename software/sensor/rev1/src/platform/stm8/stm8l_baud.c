#include "stm8l_baud.h"

uint16_t stm8l_baud_divisor(uint32_t clock_hz, uint32_t baud)
{
    uint32_t quotient;
    if (baud == 0 || clock_hz < baud) {
        return 0;
    }
    quotient = (clock_hz - baud + baud / 2) / baud;
    if (quotient < 15 || quotient > 65534UL) {
        return 0;
    }
    return (uint16_t)(quotient + 1);
}