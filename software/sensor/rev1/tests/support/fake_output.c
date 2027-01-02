#include "fake_output.h"
#include "platform/output.h"

uint8_t fake_output_values[512];
size_t fake_output_count;

void fake_output_reset(void)
{
    fake_output_count = 0;
}

void platform_output_publish(uint8_t value)
{
    if (fake_output_count < sizeof(fake_output_values)) {
        fake_output_values[fake_output_count] = value;
    }
    ++fake_output_count;
}