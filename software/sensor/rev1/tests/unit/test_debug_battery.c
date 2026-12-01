#include "unity.h"
#include "platform/sensor.h"
#include "app/packet.h"

void setUp(void) { platform_battery_cancel(); }
void tearDown(void) { platform_battery_cancel(); }

static void test_debug_reports_fixed_three_volt_packet_level(void)
{
    uint16_t sample;
    uint32_t millivolts;
    uint8_t packet[SENSOR_PACKET_SIZE];
    uint8_t event;
    for (event = 0; event < 3; ++event) {
        uint32_t now = event == 0 ? 0 : (event == 1 ? 65536UL : 0xffffffffUL);
        TEST_ASSERT_TRUE(platform_battery_start(now));
        TEST_ASSERT_EQUAL(PLATFORM_DONE, platform_battery_poll(now, &sample));
        TEST_ASSERT_EQUAL_UINT16(1671, sample);
        TEST_ASSERT_TRUE(battery_millivolts(sample, &millivolts));
        TEST_ASSERT_EQUAL_UINT32(2999, millivolts);
        TEST_ASSERT_EQUAL_UINT8(12, battery_quantize(millivolts));
        TEST_ASSERT_TRUE(packet_encode(packet, 0x12345678UL, SENSOR_STATUS,
                                      SENSOR_REED_CLOSED, battery_quantize(millivolts)));
        TEST_ASSERT_EQUAL_HEX8(0x2c, packet[4]);
        TEST_ASSERT_EQUAL(PLATFORM_ERROR, platform_battery_poll(now, &sample));
    }
}

static void test_debug_cancel_and_invalid_calls(void)
{
    uint16_t sample = 0xbeef;
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, platform_battery_poll(0, &sample));
    TEST_ASSERT_EQUAL_HEX16(0xbeef, sample);
    TEST_ASSERT_TRUE(platform_battery_start(0));
    TEST_ASSERT_FALSE(platform_battery_start(1));
    platform_battery_cancel();
    platform_battery_cancel();
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, platform_battery_poll(2, &sample));
    TEST_ASSERT_TRUE(platform_battery_start(3));
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, platform_battery_poll(3, NULL));
    TEST_ASSERT_TRUE(platform_battery_start(4));
    TEST_ASSERT_EQUAL(PLATFORM_DONE, platform_battery_poll(4, &sample));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_debug_reports_fixed_three_volt_packet_level);
    RUN_TEST(test_debug_cancel_and_invalid_calls);
    return UNITY_END();
}