#include "unity.h"
#include "app/inputs.h"

void setUp(void) {}
void tearDown(void) {}

static void edge(PlatformContact *contact, uint32_t tick, bool high)
{
    contact->edge_tick = tick;
    contact->high = high;
    ++contact->generation;
}

static void test_SWR020_exact_boundaries_both_edges(void)
{
    PlatformContact contact = {0, 0, true};
    InputDebounce state;
    input_debounce_init(&state, &contact);
    TEST_ASSERT_FALSE(input_debounce_poll(&state, &contact, 100));
    edge(&contact, 100, false);
    TEST_ASSERT_FALSE(input_debounce_poll(&state, &contact, 119));
    TEST_ASSERT_TRUE(input_debounce_poll(&state, &contact, 120));
    TEST_ASSERT_FALSE(state.stable_high);
    TEST_ASSERT_EQUAL_UINT32(120, state.accepted_tick);
    TEST_ASSERT_FALSE(input_debounce_poll(&state, &contact, 121));
    edge(&contact, 200, true);
    TEST_ASSERT_FALSE(input_debounce_poll(&state, &contact, 219));
    TEST_ASSERT_TRUE(input_debounce_poll(&state, &contact, 220));
    TEST_ASSERT_TRUE(state.stable_high);
    TEST_ASSERT_FALSE(state.pending);
}

static void test_SWR020_bounce_and_same_level_generation(void)
{
    PlatformContact contact = {0, 0, true};
    InputDebounce state;
    input_debounce_init(&state, &contact);
    edge(&contact, 10, false);
    TEST_ASSERT_FALSE(input_debounce_poll(&state, &contact, 10));
    edge(&contact, 15, true);
    edge(&contact, 16, false);
    TEST_ASSERT_FALSE(input_debounce_poll(&state, &contact, 30));
    TEST_ASSERT_FALSE(input_debounce_poll(&state, &contact, 35));
    TEST_ASSERT_TRUE(input_debounce_poll(&state, &contact, 36));
    edge(&contact, 40, true);
    edge(&contact, 41, false);
    TEST_ASSERT_FALSE(input_debounce_poll(&state, &contact, 61));
    TEST_ASSERT_FALSE(state.pending);
}

static void test_SWR020_inputs_are_independent(void)
{
    PlatformContact reed = {0, 0, true};
    PlatformContact button = {0, 0, true};
    InputDebounce reed_state;
    InputDebounce button_state;
    input_debounce_init(&reed_state, &reed);
    input_debounce_init(&button_state, &button);
    edge(&reed, 10, false);
    edge(&button, 10, false);
    TEST_ASSERT_FALSE(input_debounce_poll(&reed_state, &reed, 10));
    TEST_ASSERT_FALSE(input_debounce_poll(&button_state, &button, 10));
    edge(&button, 15, true);
    edge(&button, 19, false);
    TEST_ASSERT_TRUE(input_debounce_poll(&reed_state, &reed, 30));
    TEST_ASSERT_FALSE(input_debounce_poll(&button_state, &button, 30));
    TEST_ASSERT_TRUE(input_debounce_poll(&button_state, &button, 39));
    edge(&reed, 50, true);
    edge(&button, 50, true);
    TEST_ASSERT_TRUE(input_debounce_poll(&reed_state, &reed, 70));
    TEST_ASSERT_TRUE(input_debounce_poll(&button_state, &button, 70));
}

static void test_SWR020_tick_and_generation_wrap(void)
{
    PlatformContact contact = {0, UINT16_MAX, true};
    InputDebounce state;
    input_debounce_init(&state, &contact);
    edge(&contact, UINT32_MAX - 10, false);
    TEST_ASSERT_FALSE(input_debounce_poll(&state, &contact, 8));
    TEST_ASSERT_TRUE(input_debounce_poll(&state, &contact, 9));
    TEST_ASSERT_EQUAL_UINT32(9, state.accepted_tick);
    TEST_ASSERT_FALSE(input_debounce_poll(&state, &contact, 10));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR020_exact_boundaries_both_edges);
    RUN_TEST(test_SWR020_bounce_and_same_level_generation);
    RUN_TEST(test_SWR020_inputs_are_independent);
    RUN_TEST(test_SWR020_tick_and_generation_wrap);
    return UNITY_END();
}