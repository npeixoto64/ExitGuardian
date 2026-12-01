#include "unity.h"
#include "app/inputs.h"

static ButtonGesture gesture;
static InputDebounce button;

void setUp(void)
{
    PlatformContact contact = {0, 0, true};
    input_debounce_init(&button, &contact);
    button_init(&gesture, false);
}

void tearDown(void) {}

static ButtonEvent step(bool pressed, bool changed, uint32_t now)
{
    button.stable_high = !pressed;
    if (changed) {
        button.accepted_tick = now;
    }
    return button_poll(&gesture, &button, changed, now);
}

static void first_short(uint32_t start)
{
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(true, true, start));
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(false, true, start + 100));
}

static void test_SWR022_single_and_double_boundary(void)
{
    uint32_t interval;
    first_short(0);
    TEST_ASSERT_TRUE(button_pending(&gesture));
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(false, false, 499));
    TEST_ASSERT_EQUAL(BUTTON_SINGLE, step(false, false, 500));
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(false, false, 501));
    for (interval = 399; interval <= 401; ++interval) {
        button_init(&gesture, false);
        first_short(0);
        TEST_ASSERT_EQUAL(interval <= 400 ? BUTTON_NONE : BUTTON_SINGLE,
                          step(true, true, 100 + interval));
        TEST_ASSERT_EQUAL(interval <= 400 ? BUTTON_DOUBLE : BUTTON_NONE,
                          step(false, true, 150 + interval));
        TEST_ASSERT_EQUAL(BUTTON_NONE, step(false, false, 3000));
    }
}

static void test_SWR022_first_and_second_long_are_exclusive(void)
{
    uint8_t second;
    for (second = 0; second <= 1; ++second) {
        button_init(&gesture, false);
        if (second) {
            first_short(0);
        }
        TEST_ASSERT_EQUAL(BUTTON_NONE, step(true, true, 200));
        TEST_ASSERT_EQUAL(BUTTON_NONE, step(true, false, 2199));
        TEST_ASSERT_EQUAL(BUTTON_LONG, step(true, false, 2200));
        TEST_ASSERT_FALSE(button_pending(&gesture));
        TEST_ASSERT_EQUAL(BUTTON_NONE, step(true, false, 2201));
        TEST_ASSERT_EQUAL(BUTTON_NONE, step(false, true, 2300));
        TEST_ASSERT_EQUAL(BUTTON_NONE, step(false, false, 3000));
    }
}

static void test_SWR022_second_release_duration_boundaries(void)
{
    uint32_t duration;
    for (duration = 1999; duration <= 2001; ++duration) {
        button_init(&gesture, false);
        first_short(0);
        TEST_ASSERT_EQUAL(BUTTON_NONE, step(true, true, 200));
        TEST_ASSERT_EQUAL(duration < 2000 ? BUTTON_DOUBLE : BUTTON_LONG,
                          step(false, true, 200 + duration));
        TEST_ASSERT_EQUAL(BUTTON_NONE, step(false, false, 3000));
    }
}

static void test_SWR022_release_before_rearm_and_fresh_third_press(void)
{
    button_init(&gesture, true);
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(true, false, 3000));
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(false, true, 3100));
    first_short(3200);
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(true, true, 3400));
    TEST_ASSERT_EQUAL(BUTTON_DOUBLE, step(false, true, 3500));
    button_init(&gesture, true);
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(true, false, 6000));
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(false, true, 6100));
    first_short(6200);
    TEST_ASSERT_EQUAL(BUTTON_SINGLE, step(false, false, 6700));
    first_short(7000);
    TEST_ASSERT_EQUAL(BUTTON_SINGLE, step(false, false, 7500));
}

static void test_SWR022_tick_wrap_and_late_poll(void)
{
    uint32_t start = UINT32_MAX - 200;
    first_short(start);
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(true, true, start + 500));
    TEST_ASSERT_EQUAL(BUTTON_DOUBLE, step(false, true, start + 600));
    button_init(&gesture, false);
    TEST_ASSERT_EQUAL(BUTTON_NONE, step(true, true, UINT32_MAX - 1000));
    TEST_ASSERT_EQUAL(BUTTON_LONG, step(true, false, 999));
    button_init(&gesture, false);
    first_short(0);
    button.stable_high = false;
    button.accepted_tick = 500;
    TEST_ASSERT_EQUAL(BUTTON_NONE, button_poll(&gesture, &button, true, 501));
    TEST_ASSERT_EQUAL(BUTTON_DOUBLE, step(false, true, 550));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR022_single_and_double_boundary);
    RUN_TEST(test_SWR022_first_and_second_long_are_exclusive);
    RUN_TEST(test_SWR022_second_release_duration_boundaries);
    RUN_TEST(test_SWR022_release_before_rearm_and_fresh_third_press);
    RUN_TEST(test_SWR022_tick_wrap_and_late_poll);
    return UNITY_END();
}