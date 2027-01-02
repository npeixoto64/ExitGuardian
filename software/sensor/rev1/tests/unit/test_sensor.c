#include "unity.h"
#include "app/sensor.h"
#include "fake_sensor.h"
#include <string.h>

static Sensor sensor;
static PlatformInputs observed;

void setUp(void)
{
    fake_sensor_reset();
    memset(&sensor, 0, sizeof(sensor));
    sensor_init(&sensor, 0x12345678UL, 0);
}

void tearDown(void) { TEST_ASSERT_FALSE(fake_sensor.trace_overflow); }

static SensorAction poll(uint32_t now, bool radio_finished)
{
    fake_sensor.inputs.tick = now;
    platform_inputs_snapshot(&observed);
    return sensor_poll(&sensor, &observed, radio_finished);
}

static void contact(bool reed, bool high, uint32_t now)
{
    fake_sensor.inputs.tick = now;
    fake_sensor_contact(reed, high);
}

static void idle(void)
{
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1000, true));
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_FALSE(sensor_timed(&sensor));
}

static void battery_ready(uint32_t now)
{
    fake_sensor.battery_sample = 1638;
    fake_sensor.battery_result = PLATFORM_DONE;
    TEST_ASSERT_EQUAL(SENSOR_SEND_PACKET, poll(now, true));
    TEST_ASSERT_TRUE(fake_sensor.led);
    TEST_ASSERT_FALSE(fake_sensor.battery_active);
}

static size_t action_count(FakeSensorAction action)
{
    size_t index;
    size_t count = 0;
    for (index = 0; index < fake_sensor.trace_count; ++index) {
        if (fake_sensor.trace[index].action == action) {
            ++count;
        }
    }
    return count;
}

static void test_SWR028_startup_ignore_and_held_release(void)
{
    contact(true, false, 999);
    contact(false, false, 999);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(999, true));
    TEST_ASSERT_TRUE(fake_sensor.led);
    idle();
    TEST_ASSERT_FALSE(sensor.reed.stable_high);
    TEST_ASSERT_EQUAL(BUTTON_WAIT_RELEASE, sensor.gesture.phase);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1001, true));
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(4000, true));
    contact(false, true, 4010);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(4030, true));
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    contact(false, false, 4040);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(4060, true));
    contact(false, true, 4070);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(4090, true));
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(4490, true));
    TEST_ASSERT_EQUAL(SENSOR_BATTERY, sensor.phase);
    TEST_ASSERT_EQUAL(SENSOR_SINGLE_EVENT, sensor.cause);
}

static void test_SWR021_both_reed_edges_and_independent_completion(void)
{
    idle();
    contact(true, false, 1010);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1029, true));
    TEST_ASSERT_FALSE(fake_sensor.battery_active);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1030, true));
    TEST_ASSERT_TRUE(fake_sensor.battery_active);
    TEST_ASSERT_FALSE(fake_sensor.led);
    battery_ready(1031);
    TEST_ASSERT_EQUAL_HEX8(0x2d, sensor.packet[4]);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1181, true));
    TEST_ASSERT_TRUE(fake_sensor.led);
    TEST_ASSERT_EQUAL(SENSOR_TRANSMITTING, sensor.phase);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1231, true));
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    contact(true, true, 1240);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1260, true));
    battery_ready(1261);
    TEST_ASSERT_EQUAL_HEX8(0x1d, sensor.packet[4]);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1461, false));
    TEST_ASSERT_FALSE(fake_sensor.led);
    TEST_ASSERT_EQUAL(SENSOR_TRANSMITTING, sensor.phase);
    TEST_ASSERT_TRUE(sensor_timed(&sensor));
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1511, true));
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1600, true));
    TEST_ASSERT_FALSE(fake_sensor.battery_active);
}

static void test_SWR029_busy_inputs_never_mutate_or_replay(void)
{
    uint8_t packet[5];
    idle();
    contact(true, false, 1010);
    (void)poll(1030, true);
    contact(true, true, 1031);
    contact(false, false, 1031);
    battery_ready(1032);
    memcpy(packet, sensor.packet, sizeof(packet));
    fake_sensor_gdo(true);
    (void)poll(1100, false);
    fake_sensor_gdo(false);
    (void)poll(1132, true);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(packet, sensor.packet, 5);
    TEST_ASSERT_EQUAL(SENSOR_REED_CLOSED_EVENT, sensor.cause);
    (void)poll(1232, true);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_TRUE(sensor.reed.stable_high);
    TEST_ASSERT_EQUAL(BUTTON_WAIT_RELEASE, sensor.gesture.phase);
    (void)poll(4000, true);
    TEST_ASSERT_FALSE(fake_sensor.battery_active);
    contact(false, true, 4010);
    (void)poll(4030, true);
    TEST_ASSERT_FALSE(fake_sensor.battery_active);
    contact(true, false, 4040);
    (void)poll(4060, true);
    TEST_ASSERT_TRUE(fake_sensor.battery_active);
}

static void test_SWR022_simultaneous_commands_both_reed_directions(void)
{
    uint8_t event;
    uint8_t initial_high;
    for (event = BUTTON_SINGLE; event <= BUTTON_LONG; ++event) {
        for (initial_high = 0; initial_high < 2; ++initial_high) {
            setUp();
            fake_sensor.inputs.reed.high = initial_high != 0;
            idle();
            contact(false, false, 1010);
            (void)poll(1030, true);
            if (event != BUTTON_LONG) {
                contact(false, true, 1040);
                (void)poll(1060, true);
            }
            if (event == BUTTON_DOUBLE) {
                contact(false, false, 1100);
                (void)poll(1120, true);
                contact(false, true, 1140);
                contact(true, initial_high == 0, 1140);
                (void)poll(1160, true);
            } else {
                uint32_t deadline = event == BUTTON_SINGLE ? 1460 : 3030;
                contact(true, initial_high == 0, deadline - 20);
                (void)poll(deadline, true);
            }
            TEST_ASSERT_EQUAL(SENSOR_BATTERY, sensor.phase);
            TEST_ASSERT_EQUAL_UINT8(SENSOR_SINGLE_EVENT + event - BUTTON_SINGLE, sensor.cause);
            battery_ready(fake_sensor.inputs.tick + 1);
            TEST_ASSERT_EQUAL_UINT8(event == BUTTON_DOUBLE ? SENSOR_PAIR :
                (event == BUTTON_LONG ? SENSOR_UNPAIR : SENSOR_STATUS), sensor.packet[4] >> 6);
            TEST_ASSERT_EQUAL_UINT8(initial_high ? SENSOR_REED_CLOSED : SENSOR_REED_OPEN,
                                   (sensor.packet[4] >> 4) & 3);
            (void)poll(sensor.started + 200, true);
            (void)poll(fake_sensor.inputs.tick + 2500, true);
            TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
            TEST_ASSERT_FALSE(fake_sensor.battery_active);
            TEST_ASSERT_EQUAL_UINT32(1, action_count(FAKE_BATTERY_START));
            TEST_ASSERT_EQUAL_UINT32(2, action_count(FAKE_LED_ON));
            tearDown();
        }
    }
}

static void test_SWR021_unfinished_gesture_does_not_preempt_reed(void)
{
    idle();
    contact(false, false, 1010);
    contact(true, false, 1010);
    (void)poll(1030, true);
    TEST_ASSERT_EQUAL(SENSOR_REED_CLOSED_EVENT, sensor.cause);
    battery_ready(1031);
    (void)poll(1231, true);
    TEST_ASSERT_EQUAL(BUTTON_WAIT_RELEASE, sensor.gesture.phase);
    (void)poll(4000, true);
    TEST_ASSERT_FALSE(fake_sensor.battery_active);
}

static void test_SWR025_ADC_deadline_and_failure_rearm(void)
{
    uint8_t offset;
    for (offset = 9; offset <= 11; ++offset) {
        setUp();
        idle();
        contact(true, false, 1010);
        (void)poll(1030, true);
        fake_sensor.battery_result = PLATFORM_DONE;
        fake_sensor.battery_sample = 1638;
        TEST_ASSERT_EQUAL(offset <= 10 ? SENSOR_SEND_PACKET : SENSOR_BATTERY_ERROR,
                          poll(1030 + offset, true));
    }
    setUp();
    idle();
    contact(true, false, 1010);
    (void)poll(1030, true);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, poll(1039, true));
    contact(true, true, 1040);
    TEST_ASSERT_EQUAL(SENSOR_BATTERY_ERROR, poll(1040, true));
    TEST_ASSERT_FALSE(fake_sensor.led);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    (void)poll(1060, true);
    TEST_ASSERT_FALSE(fake_sensor.battery_active);
    contact(true, false, 1070);
    (void)poll(1090, true);
    fake_sensor.battery_result = PLATFORM_DONE;
    fake_sensor.battery_sample = 0;
    TEST_ASSERT_EQUAL(SENSOR_BATTERY_ERROR, poll(1091, true));
}

static void test_SWR025_ordering_and_busy_recovery(void)
{
    uint8_t packet[5];
    size_t before;
    idle();
    before = fake_sensor.trace_count;
    contact(true, false, 1010);
    (void)poll(1030, true);
    TEST_ASSERT_EQUAL(FAKE_BATTERY_START, fake_sensor.trace[before].action);
    battery_ready(1031);
    TEST_ASSERT_EQUAL(FAKE_BATTERY_POLL, fake_sensor.trace[before + 1].action);
    TEST_ASSERT_EQUAL(FAKE_BATTERY_CANCEL, fake_sensor.trace[before + 2].action);
    TEST_ASSERT_EQUAL(FAKE_LED_ON, fake_sensor.trace[before + 3].action);
    memcpy(packet, sensor.packet, sizeof(packet));
    contact(true, true, 1040);
    contact(false, false, 1040);
    (void)poll(1100, false);
    contact(false, true, 1110);
    (void)poll(1130, false);
    (void)poll(1200, true);
    TEST_ASSERT_EQUAL(SENSOR_TRANSMITTING, sensor.phase);
    TEST_ASSERT_TRUE(fake_sensor.led);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(packet, sensor.packet, 5);
    (void)poll(1231, true);
    (void)poll(3000, true);
    TEST_ASSERT_EQUAL_UINT32(1, action_count(FAKE_BATTERY_START));
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    contact(true, false, 3010);
    (void)poll(3030, true);
    TEST_ASSERT_EQUAL_UINT32(2, action_count(FAKE_BATTERY_START));
    TEST_ASSERT_FALSE(fake_sensor.led);
}

static void inject_reed(void)
{
    fake_sensor_contact(true, !fake_sensor.inputs.reed.high);
}

static void test_SWR029_rearm_and_sleep_races(void)
{
    fake_sensor.rearm_hook = inject_reed;
    idle();
    fake_sensor.rearm_hook = NULL;
    TEST_ASSERT_FALSE(platform_sensor_sleep(&observed, false));
    (void)poll(1020, true);
    TEST_ASSERT_EQUAL(SENSOR_BATTERY, sensor.phase);
    battery_ready(1021);
    (void)poll(1221, true);
    platform_inputs_snapshot(&observed);
    fake_sensor.sleep_hook = inject_reed;
    TEST_ASSERT_FALSE(platform_sensor_sleep(&observed, sensor_timed(&sensor)));
    fake_sensor.sleep_hook = NULL;
    (void)poll(1241, true);
    TEST_ASSERT_EQUAL(SENSOR_BATTERY, sensor.phase);
}

static void test_SWR028_wrap_and_recovery_completion(void)
{
    uint32_t start = UINT32_MAX - 500;
    sensor_init(&sensor, 0x12345678UL, start);
    (void)poll(start + 999, true);
    TEST_ASSERT_TRUE(fake_sensor.led);
    (void)poll(start + 1000, false);
    TEST_ASSERT_FALSE(fake_sensor.led);
    TEST_ASSERT_EQUAL(SENSOR_STARTUP, sensor.phase);
    (void)poll(start + 1001, true);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    contact(true, false, UINT32_MAX - 100);
    (void)poll(UINT32_MAX - 80, true);
    battery_ready(UINT32_MAX - 79);
    contact(false, false, UINT32_MAX - 70);
    (void)poll(20, false);
    TEST_ASSERT_TRUE(fake_sensor.led);
    (void)poll(120, false);
    TEST_ASSERT_FALSE(fake_sensor.led);
    TEST_ASSERT_EQUAL(SENSOR_TRANSMITTING, sensor.phase);
    (void)poll(121, true);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_EQUAL(BUTTON_WAIT_RELEASE, sensor.gesture.phase);
}

static void test_SWR022_third_press_busy_ignored_then_fresh_idle_press(void)
{
    idle();
    contact(false, false, 1010);
    (void)poll(1030, true);
    contact(false, true, 1040);
    (void)poll(1060, true);
    contact(false, false, 1100);
    (void)poll(1120, true);
    contact(false, true, 1140);
    (void)poll(1160, true);
    TEST_ASSERT_EQUAL_UINT8(SENSOR_DOUBLE_EVENT, sensor.cause);
    battery_ready(1161);
    TEST_ASSERT_EQUAL_UINT8(SENSOR_PAIR, sensor.packet[4] >> 6);
    contact(false, false, 1180);
    (void)poll(1200, false);
    TEST_ASSERT_EQUAL(SENSOR_TRANSMITTING, sensor.phase);
    (void)poll(1361, true);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_EQUAL(BUTTON_WAIT_RELEASE, sensor.gesture.phase);
    (void)poll(4000, true);
    TEST_ASSERT_EQUAL_UINT32(1, action_count(FAKE_BATTERY_START));
    contact(false, true, 4010);
    (void)poll(4030, true);
    TEST_ASSERT_EQUAL(BUTTON_IDLE, sensor.gesture.phase);
    contact(false, false, 4040);
    (void)poll(4060, true);
    contact(false, true, 4070);
    (void)poll(4090, true);
    (void)poll(4490, true);
    TEST_ASSERT_EQUAL(SENSOR_BATTERY, sensor.phase);
    TEST_ASSERT_EQUAL_UINT8(SENSOR_SINGLE_EVENT, sensor.cause);
    TEST_ASSERT_EQUAL_UINT32(2, action_count(FAKE_BATTERY_START));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR028_startup_ignore_and_held_release);
    RUN_TEST(test_SWR021_both_reed_edges_and_independent_completion);
    RUN_TEST(test_SWR029_busy_inputs_never_mutate_or_replay);
    RUN_TEST(test_SWR022_simultaneous_commands_both_reed_directions);
    RUN_TEST(test_SWR021_unfinished_gesture_does_not_preempt_reed);
    RUN_TEST(test_SWR025_ADC_deadline_and_failure_rearm);
    RUN_TEST(test_SWR025_ordering_and_busy_recovery);
    RUN_TEST(test_SWR029_rearm_and_sleep_races);
    RUN_TEST(test_SWR028_wrap_and_recovery_completion);
    RUN_TEST(test_SWR022_third_press_busy_ignored_then_fresh_idle_press);
    return UNITY_END();
}