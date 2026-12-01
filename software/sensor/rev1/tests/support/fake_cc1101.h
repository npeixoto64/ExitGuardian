#ifndef FAKE_CC1101_H
#define FAKE_CC1101_H

#include <stdbool.h>
#include <stdint.h>
#include "app/packet.h"

#define FAKE_CC1101_EVENTS 8u
#define FAKE_CC1101_OPCODES 512u

typedef struct {
    uint8_t registers[47];
    uint8_t fifo[SENSOR_PACKET_SIZE];
    uint8_t sent[FAKE_CC1101_EVENTS][SENSOR_PACKET_SIZE];
    uint32_t stx_tick[FAKE_CC1101_EVENTS];
    unsigned stx_count;
    uint8_t opcodes[FAKE_CC1101_OPCODES];
    unsigned opcode_count;
    unsigned fifo_loads;
    unsigned fail_fifo_load;
    unsigned sleep_count;
    uint32_t sleep_tick;
    uint8_t unexpected_opcode;
    bool suppress_gdo;
} FakeCc1101;

extern FakeCc1101 fake_cc1101;
void fake_cc1101_reset(void);
void fake_cc1101_reply(void);

#endif
