#ifndef FAKE_OUTPUT_H
#define FAKE_OUTPUT_H

#include <stddef.h>
#include <stdint.h>

extern uint8_t fake_output_values[512];
extern size_t fake_output_count;
void fake_output_reset(void);

#endif