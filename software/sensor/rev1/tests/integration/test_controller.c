#include "unity.h"
#include "app/controller.h"
#include "fake_output.h"

void setUp(void) { fake_output_reset(); }
void tearDown(void) {}

static void test_SWR005_controller_publishes_transitions(void)
{
    Controller controller;
    const uint8_t expected[] = {0, 1, 2, 2, 0};
    TEST_ASSERT_TRUE(controller_init(&controller, 2));
    controller_step(&controller);
    controller_step(&controller);
    controller_step(&controller);
    TEST_ASSERT_FALSE(controller_init(&controller, 0));
    TEST_ASSERT_EQUAL_UINT(4, fake_output_count);
    TEST_ASSERT_EQUAL_UINT8(2, controller.counter.value);
    controller_reset(&controller);
    TEST_ASSERT_EQUAL_UINT(sizeof(expected), fake_output_count);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, fake_output_values, sizeof(expected));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR005_controller_publishes_transitions);
    return UNITY_END();
}