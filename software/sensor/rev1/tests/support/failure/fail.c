#include "unity.h"
#include "app/controller.h"
#include "fake_output.h"

void setUp(void) { fake_output_reset(); }
void tearDown(void) {}

static void deliberate_failure(void)
{
#ifdef TEST_INTEGRATION
    Controller controller;
    TEST_ASSERT_TRUE(controller_init(&controller, 2));
    controller_step(&controller);
    TEST_ASSERT_EQUAL_UINT8(99, fake_output_values[1]);
#else
    Counter counter;
    TEST_ASSERT_TRUE(counter_init(&counter, 2));
    TEST_ASSERT_EQUAL_UINT8(99, counter_advance(&counter));
#endif
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(deliberate_failure);
    return UNITY_END();
}