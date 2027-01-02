#include "unity.h"
#include "app/counter.h"

void setUp(void) {}
void tearDown(void) {}

static void test_SWR004_initialization_and_saturation(void)
{
    Counter counter;
    unsigned int step;
    TEST_ASSERT_TRUE(counter_init(&counter, 1));
    TEST_ASSERT_EQUAL_UINT8(0, counter.value);
    TEST_ASSERT_EQUAL_UINT8(1, counter_advance(&counter));
    TEST_ASSERT_EQUAL_UINT8(1, counter_advance(&counter));
    TEST_ASSERT_TRUE(counter_init(&counter, 255));
    for (step = 1; step <= 255; ++step) {
        TEST_ASSERT_EQUAL_UINT8(step, counter_advance(&counter));
    }
    for (step = 0; step < 10; ++step) {
        TEST_ASSERT_EQUAL_UINT8(255, counter_advance(&counter));
    }
    counter_reset(&counter);
    TEST_ASSERT_EQUAL_UINT8(0, counter.value);
    TEST_ASSERT_EQUAL_UINT8(1, counter_advance(&counter));
}

static void test_SWR004_invalid_limit_preserves_state(void)
{
    Counter counter;
    TEST_ASSERT_TRUE(counter_init(&counter, 10));
    TEST_ASSERT_EQUAL_UINT8(1, counter_advance(&counter));
    TEST_ASSERT_FALSE(counter_init(&counter, 0));
    TEST_ASSERT_EQUAL_UINT8(1, counter.value);
    TEST_ASSERT_EQUAL_UINT8(10, counter.limit);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR004_initialization_and_saturation);
    RUN_TEST(test_SWR004_invalid_limit_preserves_state);
    return UNITY_END();
}