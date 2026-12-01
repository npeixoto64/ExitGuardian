#include "unity.h"
#include "app/packet.h"
#include <string.h>

void setUp(void) {}
void tearDown(void) {}

static void test_SWR024_all_valid_fields_and_guards(void)
{
    const uint32_t identities[] = {0, 0x12345678UL, 0xffffffffUL};
    unsigned int identity_index;
    uint8_t command;
    uint8_t reed;
    uint8_t battery;
    uint8_t guarded[7];
    for (identity_index = 0; identity_index < 3; ++identity_index) {
        uint32_t identity = identities[identity_index];
        for (command = 0; command <= 2; ++command) {
            for (reed = 1; reed <= 2; ++reed) {
                for (battery = 0; battery < 16; ++battery) {
                    memset(guarded, 0xa5, sizeof(guarded));
                    TEST_ASSERT_TRUE(packet_encode(&guarded[1], identity, command, reed, battery));
                    TEST_ASSERT_EQUAL_HEX8(0xa5, guarded[0]);
                    TEST_ASSERT_EQUAL_HEX8(0xa5, guarded[6]);
                    TEST_ASSERT_EQUAL_HEX32(identity, ((uint32_t)guarded[1] << 24) |
                        ((uint32_t)guarded[2] << 16) | ((uint32_t)guarded[3] << 8) | guarded[4]);
                    TEST_ASSERT_EQUAL_UINT8(command, guarded[5] >> 6);
                    TEST_ASSERT_EQUAL_UINT8(reed, (guarded[5] >> 4) & 3);
                    TEST_ASSERT_EQUAL_UINT8(battery, guarded[5] & 15);
                }
            }
        }
    }
    TEST_ASSERT_TRUE(packet_encode(&guarded[1], 0x12345678UL, SENSOR_STATUS, SENSOR_REED_CLOSED, 12));
    {
        const uint8_t expected[5] = {0x12, 0x34, 0x56, 0x78, 0x2c};
        TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, &guarded[1], 5);
    }
}

static void test_SWR024_invalid_fields_do_not_write(void)
{
    uint16_t value;
    uint8_t packet[5];
    const uint8_t unchanged[5] = {0xa5, 0xa5, 0xa5, 0xa5, 0xa5};
    memcpy(packet, unchanged, sizeof(packet));
    TEST_ASSERT_FALSE(packet_encode(NULL, 0, 0, 1, 0));
    for (value = 0; value <= 255; ++value) {
        if (value > 2) {
            TEST_ASSERT_FALSE(packet_encode(packet, 0, (uint8_t)value, 1, 0));
        }
        if (value != 1 && value != 2) {
            TEST_ASSERT_FALSE(packet_encode(packet, 0, 0, (uint8_t)value, 0));
        }
        if (value > 15) {
            TEST_ASSERT_FALSE(packet_encode(packet, 0, 0, 1, (uint8_t)value));
        }
        TEST_ASSERT_EQUAL_UINT8_ARRAY(unchanged, packet, 5);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR024_all_valid_fields_and_guards);
    RUN_TEST(test_SWR024_invalid_fields_do_not_write);
    return UNITY_END();
}