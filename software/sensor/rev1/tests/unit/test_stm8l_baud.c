#include <stdint.h>
#include "unity.h"
#include "stm8l_baud.h"

void setUp(void) {}
void tearDown(void) {}

static uint16_t reference(uint32_t clock_hz, uint32_t baud)
{
    uint64_t rounded;
    if (clock_hz == 0 || baud == 0) {
        return 0;
    }
    rounded = ((uint64_t)clock_hz * 2 + baud) / ((uint64_t)baud * 2);
    return rounded >= 16 && rounded <= 65535 ? (uint16_t)rounded : 0;
}

static void test_SWR015_fixed_vectors(void)
{
    TEST_ASSERT_EQUAL_UINT16(139, stm8l_baud_divisor(16000000, 115200));
    TEST_ASSERT_EQUAL_UINT16(1667, stm8l_baud_divisor(16000000, 9600));
    TEST_ASSERT_EQUAL_UINT16(16, stm8l_baud_divisor(16000000, 1000000));
    TEST_ASSERT_EQUAL_UINT16(100, stm8l_baud_divisor(1004, 10));
    TEST_ASSERT_EQUAL_UINT16(101, stm8l_baud_divisor(1005, 10));
    TEST_ASSERT_EQUAL_UINT16(101, stm8l_baud_divisor(1006, 10));
    TEST_ASSERT_EQUAL_UINT16(0, stm8l_baud_divisor(154, 10));
    TEST_ASSERT_EQUAL_UINT16(16, stm8l_baud_divisor(155, 10));
    TEST_ASSERT_EQUAL_UINT16(16, stm8l_baud_divisor(156, 10));
    TEST_ASSERT_EQUAL_UINT16(65535, stm8l_baud_divisor(655354, 10));
    TEST_ASSERT_EQUAL_UINT16(0, stm8l_baud_divisor(655355, 10));
    TEST_ASSERT_EQUAL_UINT16(0, stm8l_baud_divisor(655356, 10));
    TEST_ASSERT_EQUAL_UINT16(0, stm8l_baud_divisor(0, 115200));
    TEST_ASSERT_EQUAL_UINT16(0, stm8l_baud_divisor(16000000, 0));
    TEST_ASSERT_EQUAL_UINT16(0, stm8l_baud_divisor(0, 0));
    TEST_ASSERT_EQUAL_UINT16(0, stm8l_baud_divisor(UINT32_MAX, 1));
    TEST_ASSERT_EQUAL_UINT16(0, stm8l_baud_divisor(UINT32_MAX, UINT32_MAX));
    TEST_ASSERT_EQUAL_UINT16(16, stm8l_baud_divisor(UINT32_MAX, 268435456));
    TEST_ASSERT_EQUAL_UINT16(65535, stm8l_baud_divisor(UINT32_MAX, 65537));
    TEST_ASSERT_EQUAL_UINT16(0, stm8l_baud_divisor(UINT32_MAX, 65536));
}

static void test_SWR015_half_steps_and_boundaries(void)
{
    uint32_t divisor;
    for (divisor = 15; divisor <= 65536; divisor++) {
        uint32_t clock_hz;
        for (clock_hz = divisor * 10 + 4; clock_hz <= divisor * 10 + 6; clock_hz++) {
            TEST_ASSERT_EQUAL_UINT16(reference(clock_hz, 10), stm8l_baud_divisor(clock_hz, 10));
        }
        TEST_ASSERT_EQUAL_UINT16(reference(divisor, 1), stm8l_baud_divisor(divisor, 1));
    }
}

static void test_SWR015_wide_reference(void)
{
    uint32_t state = 0x79135729;
    uint32_t index;
    for (index = 0; index < 10000; index++) {
        uint32_t clock_hz;
        uint32_t baud;
        state = state * 1664525U + 1013904223U;
        clock_hz = state;
        state = state * 1664525U + 1013904223U;
        baud = state;
        TEST_ASSERT_EQUAL_UINT16(reference(clock_hz, baud), stm8l_baud_divisor(clock_hz, baud));
        baud = state % 1000000U + 1;
        TEST_ASSERT_EQUAL_UINT16(reference(clock_hz, baud), stm8l_baud_divisor(clock_hz, baud));
    }
}

static void test_SWR015_odd_baud_boundaries(void)
{
    static const uint32_t rates[] = {1, 3, 9, 65537, UINT32_MAX};
    static const uint32_t divisors[] = {0, 1, 15, 16, 65534, 65535, 65536};
    uint32_t rate_index;
    uint32_t divisor_index;
    for (rate_index = 0; rate_index < sizeof(rates) / sizeof(rates[0]); ++rate_index) {
        uint32_t baud = rates[rate_index];
        for (divisor_index = 0; divisor_index < sizeof(divisors) / sizeof(divisors[0]);
             ++divisor_index) {
            uint64_t lower = (uint64_t)divisors[divisor_index] * baud + baud / 2;
            if (lower <= UINT32_MAX) {
                uint32_t clock_hz = (uint32_t)lower;
                TEST_ASSERT_EQUAL_UINT16(reference(clock_hz, baud),
                                         stm8l_baud_divisor(clock_hz, baud));
            }
            if (lower < UINT32_MAX) {
                uint32_t clock_hz = (uint32_t)(lower + 1);
                TEST_ASSERT_EQUAL_UINT16(reference(clock_hz, baud),
                                         stm8l_baud_divisor(clock_hz, baud));
            }
        }
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR015_fixed_vectors);
    RUN_TEST(test_SWR015_half_steps_and_boundaries);
    RUN_TEST(test_SWR015_wide_reference);
    RUN_TEST(test_SWR015_odd_baud_boundaries);
    return UNITY_END();
}