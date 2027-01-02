#include "platform/output.h"

volatile uint8_t platform_output_value;

void platform_output_publish(uint8_t value)
{
    platform_output_value = value;
}