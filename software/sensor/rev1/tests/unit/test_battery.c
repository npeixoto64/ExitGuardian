#include "unity.h"
#include "app/packet.h"

void setUp(void) {}
void tearDown(void) {}

static void test_SWR025_quantization_all_boundaries(void)
{
    uint32_t millivolts;
    uint8_t expected = 0;
    uint32_t next_boundary = 1850;
    for (millivolts = 0; millivolts <= 65536; ++millivolts) {
        if (expected < 15 && millivolts == next_boundary) {
            ++expected;
            next_boundary += 100;
        }
        TEST_ASSERT_EQUAL_UINT8(expected, battery_quantize(millivolts));
    }
    TEST_ASSERT_EQUAL_UINT8(15, battery_quantize(UINT32_MAX));
    TEST_ASSERT_EQUAL_UINT8(15, battery_quantize(65536UL + 1800UL));
    TEST_ASSERT_EQUAL_UINT8(15, battery_quantize(65536UL + 1850UL));
    TEST_ASSERT_EQUAL_UINT8(15, battery_quantize(0xffff0000UL));
    TEST_ASSERT_EQUAL_UINT8(0, battery_quantize(1800));
    TEST_ASSERT_EQUAL_UINT8(1, battery_quantize(1850));
    TEST_ASSERT_EQUAL_UINT8(12, battery_quantize(3000));
    TEST_ASSERT_EQUAL_UINT8(15, battery_quantize(3300));
}

static void test_SWR025_conversion_and_invalid_samples(void)
{
    uint16_t sample;
    uint32_t millivolts = 123;
    TEST_ASSERT_FALSE(battery_millivolts(0, &millivolts));
    TEST_ASSERT_FALSE(battery_millivolts(4096, &millivolts));
    TEST_ASSERT_FALSE(battery_millivolts(UINT16_MAX, &millivolts));
    TEST_ASSERT_FALSE(battery_millivolts(1638, NULL));
    TEST_ASSERT_EQUAL_UINT32(123, millivolts);
    for (sample = 1; sample <= 4095; ++sample) {
        TEST_ASSERT_TRUE(battery_millivolts(sample, &millivolts));
        TEST_ASSERT_EQUAL_UINT32((uint32_t)((UINT64_C(1224) * 4095) / sample), millivolts);
    }
    TEST_ASSERT_TRUE(battery_millivolts(1638, &millivolts));
    TEST_ASSERT_EQUAL_UINT32(3060, millivolts);
    TEST_ASSERT_TRUE(battery_millivolts(1, &millivolts));
    TEST_ASSERT_EQUAL_UINT32(5012280, millivolts);
    TEST_ASSERT_EQUAL_UINT8(15, battery_quantize(millivolts));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR025_quantization_all_boundaries);
    RUN_TEST(test_SWR025_conversion_and_invalid_samples);
    return UNITY_END();
}