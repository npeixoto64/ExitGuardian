#include "fake_cc1101.h"
#include "fake_sensor.h"
#include <string.h>

FakeCc1101 fake_cc1101;

void fake_cc1101_reset(void)
{
    memset(&fake_cc1101, 0, sizeof(fake_cc1101));
    fake_cc1101.registers[41] = 0x59;
    fake_cc1101.registers[42] = 0x7f;
    fake_cc1101.registers[43] = 0x3f;
}

void fake_cc1101_reply(void)
{
    uint8_t opcode = fake_sensor.spi_transmit[0];
    PlatformResult result = PLATFORM_DONE;
    if (fake_cc1101.opcode_count < FAKE_CC1101_OPCODES) {
        fake_cc1101.opcodes[fake_cc1101.opcode_count] = opcode;
    }
    ++fake_cc1101.opcode_count;
    memset(fake_sensor.spi_reply, 0, sizeof(fake_sensor.spi_reply));
    switch (opcode) {
    case 0x40: memcpy(fake_cc1101.registers, fake_sensor.spi_transmit + 1, 41); break;
    case 0x6c: memcpy(fake_cc1101.registers + 44, fake_sensor.spi_transmit + 1, 3); break;
    case 0xc0: memcpy(fake_sensor.spi_reply + 1, fake_cc1101.registers, sizeof(fake_cc1101.registers)); break;
    case 0xbe: fake_sensor.spi_reply[1] = 0x50; break;
    case 0x7f:
        memcpy(fake_cc1101.fifo, fake_sensor.spi_transmit + 1, sizeof(fake_cc1101.fifo));
        ++fake_cc1101.fifo_loads;
        if (fake_cc1101.fifo_loads == fake_cc1101.fail_fifo_load) {
            result = PLATFORM_ERROR;
        }
        break;
    case 0x35:
        if (fake_cc1101.stx_count < FAKE_CC1101_EVENTS) {
            memcpy(fake_cc1101.sent[fake_cc1101.stx_count], fake_cc1101.fifo, SENSOR_PACKET_SIZE);
            fake_cc1101.stx_tick[fake_cc1101.stx_count] = fake_sensor.inputs.tick;
        }
        ++fake_cc1101.stx_count;
        if (!fake_cc1101.suppress_gdo) {
            fake_sensor_gdo(true);
            fake_sensor_gdo(false);
        }
        break;
    case 0xf5: fake_sensor.spi_reply[1] = 1; break;
    case 0x39:
        ++fake_cc1101.sleep_count;
        fake_cc1101.sleep_tick = fake_sensor.inputs.tick;
        break;
    case 0x30:
    case 0x3e:
    case 0x3d:
    case 0xfa: break;
    default: fake_cc1101.unexpected_opcode = opcode; break;
    }
    fake_sensor.spi_result = result;
}
