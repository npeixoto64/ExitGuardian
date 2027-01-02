#include "app/sensor_app.h"
#include "app/validation_log.h"
#include "fake_cc1101.h"
#include "fake_sensor.h"
#include "unity.h"
#include <stdio.h>
#include <string.h>

#define MAX_SCRIPT 32

typedef struct {
    uint32_t tick;
    bool reed;
    bool high;
} Contact;

static SensorApp app;
static Contact script[MAX_SCRIPT];
static unsigned script_count;
static bool debug_mode;
static bool battery_fail;
static uint32_t battery_delay;
static unsigned samples;
static unsigned led_on_events;
static bool led_at_sleep;
static unsigned log_count;
static char log_line[VALIDATION_LOG_CAPACITY];
static uint8_t started_packet[SENSOR_PACKET_SIZE];
static bool have_packet;
static unsigned hits[4];

void setUp(void)
{
    fake_sensor_reset();
    fake_cc1101_reset();
    memset(script, 0, sizeof(script));
    script_count = 0;
    debug_mode = false;
    battery_fail = false;
    battery_delay = 0;
    samples = 0;
    led_on_events = 0;
    led_at_sleep = false;
    log_count = 0;
    log_line[0] = '\0';
    have_packet = false;
    memset(hits, 0, sizeof(hits));
    fake_sensor.battery_sample = 1638;
}

void tearDown(void)
{
    TEST_ASSERT_FALSE(fake_sensor.trace_overflow);
    TEST_ASSERT_EQUAL_UINT8(0, fake_cc1101.unexpected_opcode);
}

bool platform_uart_write(const char *text)
{
    TEST_ASSERT_LESS_THAN(sizeof(log_line), strlen(text));
    strcpy(log_line, text);
    ++log_count;
    return true;
}

static void at(uint32_t tick, bool reed, bool high)
{
    TEST_ASSERT_LESS_THAN(MAX_SCRIPT, script_count);
    script[script_count].tick = tick;
    script[script_count].reed = reed;
    script[script_count++].high = high;
}

static void step(uint32_t tick)
{
    size_t index;
    unsigned sleeps_before;
    bool started;
    fake_sensor.trace_count = 0;
    fake_sensor.inputs.tick = tick;
    for (index = 0; index < script_count; ++index) {
        if (script[index].tick == tick) {
            fake_sensor_contact(script[index].reed, script[index].high);
        }
    }
    if (fake_sensor.battery_active) {
        fake_sensor.battery_sample = 1638;
        fake_sensor.battery_result = battery_fail ? PLATFORM_ERROR :
            (tick >= fake_sensor.battery_started + battery_delay ? PLATFORM_DONE : PLATFORM_PENDING);
    }
    sleeps_before = fake_cc1101.sleep_count;
    if (fake_sensor.spi_active) {
        fake_cc1101_reply();
    }
    if (fake_cc1101.sleep_count != sleeps_before) {
        led_at_sleep = fake_sensor.led;
    }
    started = sensor_app_step(&app, !debug_mode);
    if (started) {
        memcpy(started_packet, app.sensor.packet, sizeof(started_packet));
        have_packet = true;
        if (debug_mode) {
            TEST_ASSERT_TRUE(validation_log_emit(app.sensor.packet, app.sensor.cause));
        }
    }
    if (have_packet && app.sensor.phase == SENSOR_TRANSMITTING) {
        TEST_ASSERT_EQUAL_MEMORY(started_packet, app.sensor.packet, sizeof(started_packet));
    }
    for (index = 0; index < fake_sensor.trace_count; ++index) {
        if (fake_sensor.trace[index].action == FAKE_BATTERY_START) {
            ++samples;
        } else if (fake_sensor.trace[index].action == FAKE_LED_ON) {
            ++led_on_events;
        }
    }
}

static void run(uint32_t from, uint32_t to)
{
    uint32_t tick;
    for (tick = from; tick <= to; ++tick) {
        step(tick);
    }
}

static void start(void)
{
    sensor_app_init(&app, 0x12345678UL, 0);
}

static uint8_t command_of(const uint8_t *packet)
{
    return (uint8_t)(packet[4] >> 6);
}

static uint8_t reed_of(const uint8_t *packet)
{
    return (uint8_t)((packet[4] >> 4) & 3u);
}

static void test_SWR021_SWR022_button_command_takes_same_cycle_reed_change(void)
{
    unsigned command;
    unsigned initial_high;
    for (command = 0; command < 3; ++command) {
        for (initial_high = 0; initial_high < 2; ++initial_high) {
            setUp();
            fake_sensor.inputs.reed.high = initial_high != 0;
            start();
            at(1010, false, false);
            if (command == 0) {
                at(1050, false, true);
                at(1450, true, initial_high == 0);
            } else if (command == 1) {
                at(1050, false, true);
                at(1100, false, false);
                at(1140, false, true);
                at(1140, true, initial_high == 0);
            } else {
                at(3010, true, initial_high == 0);
                at(4500, false, true);
            }
            run(0, 6000);
            TEST_ASSERT_EQUAL_UINT(1, fake_cc1101.stx_count);
            TEST_ASSERT_EQUAL_UINT(1, samples);
            TEST_ASSERT_EQUAL_UINT8(command, command_of(fake_cc1101.sent[0]));
            TEST_ASSERT_EQUAL_UINT8(initial_high ? SENSOR_REED_CLOSED : SENSOR_REED_OPEN,
                                    reed_of(fake_cc1101.sent[0]));
            TEST_ASSERT_EQUAL_UINT8(SENSOR_SINGLE_EVENT + command, app.sensor.cause);
            TEST_ASSERT_EQUAL(SENSOR_IDLE, app.sensor.phase);
            tearDown();
        }
    }
}

static void test_SWR029_busy_activity_discarded_then_rearm_accepts_fresh_press(void)
{
    start();
    at(1100, true, false);
    at(1150, true, true);
    at(1160, true, false);
    at(1170, false, false);
    at(1190, false, true);
    at(1200, false, false);
    at(1220, false, true);
    at(1300, false, false);
    at(2000, false, true);
    at(2500, false, false);
    at(2560, false, true);
    run(0, 1900);
    TEST_ASSERT_EQUAL_UINT(1, fake_cc1101.stx_count);
    TEST_ASSERT_EQUAL_UINT(1, samples);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, app.sensor.phase);
    TEST_ASSERT_EQUAL(BUTTON_WAIT_RELEASE, app.sensor.gesture.phase);
    run(1901, 5000);
    TEST_ASSERT_EQUAL_UINT(2, fake_cc1101.stx_count);
    TEST_ASSERT_EQUAL_UINT(2, samples);
    TEST_ASSERT_EQUAL_UINT8(0, command_of(fake_cc1101.sent[0]));
    TEST_ASSERT_EQUAL_UINT8(SENSOR_REED_CLOSED, reed_of(fake_cc1101.sent[0]));
    TEST_ASSERT_EQUAL_UINT8(0, command_of(fake_cc1101.sent[1]));
    TEST_ASSERT_EQUAL_UINT8(SENSOR_REED_CLOSED, reed_of(fake_cc1101.sent[1]));
    TEST_ASSERT_TRUE(fake_cc1101.stx_tick[0] < 1400);
    TEST_ASSERT_TRUE(fake_cc1101.stx_tick[1] > 2900);
    TEST_ASSERT_EQUAL_UINT8(SENSOR_SINGLE_EVENT, app.sensor.cause);
}

static void test_SWR025_ADC_failure_sends_nothing_and_next_event_works(void)
{
    unsigned boot_opcodes;
    start();
    battery_fail = true;
    at(1100, true, false);
    at(1600, true, true);
    run(0, 1000);
    boot_opcodes = fake_cc1101.opcode_count;
    led_on_events = 0;
    run(1001, 1500);
    TEST_ASSERT_EQUAL_UINT(1, samples);
    TEST_ASSERT_EQUAL_UINT(boot_opcodes, fake_cc1101.opcode_count);
    TEST_ASSERT_EQUAL_UINT(0, fake_cc1101.stx_count);
    TEST_ASSERT_EQUAL_UINT(0, led_on_events);
    TEST_ASSERT_FALSE(fake_sensor.led);
    battery_fail = false;
    run(1501, 2500);
    TEST_ASSERT_EQUAL_UINT(2, samples);
    TEST_ASSERT_EQUAL_UINT(1, fake_cc1101.stx_count);
    TEST_ASSERT_EQUAL_UINT8(SENSOR_REED_OPEN, reed_of(fake_cc1101.sent[0]));
    TEST_ASSERT_EQUAL_UINT8(SENSOR_REED_OPEN_EVENT, app.sensor.cause);
}

static void test_SWR027_SWR032_failed_pair_is_not_resent_and_busy_press_is_dropped(void)
{
    start();
    fake_cc1101.fail_fifo_load = 1;
    at(1010, false, false);
    at(1050, false, true);
    at(1100, false, false);
    at(1140, false, true);
    at(1250, false, false);
    at(1300, false, true);
    at(2000, false, false);
    at(2060, false, true);
    run(0, 1900);
    TEST_ASSERT_EQUAL_UINT(1, fake_cc1101.fifo_loads);
    TEST_ASSERT_EQUAL_UINT(0, fake_cc1101.stx_count);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, app.sensor.phase);
    TEST_ASSERT_EQUAL_UINT8(SENSOR_DOUBLE_EVENT, app.sensor.cause);
    run(1901, 4000);
    TEST_ASSERT_EQUAL_UINT(2, fake_cc1101.fifo_loads);
    TEST_ASSERT_EQUAL_UINT(1, fake_cc1101.stx_count);
    TEST_ASSERT_EQUAL_UINT8(0, command_of(fake_cc1101.sent[0]));
    TEST_ASSERT_EQUAL_UINT8(SENSOR_SINGLE_EVENT, app.sensor.cause);
    TEST_ASSERT_EQUAL_UINT(2, samples);
}

static void test_SWR027_SWR032_uncertain_transmit_is_never_resent(void)
{
    start();
    fake_cc1101.suppress_gdo = true;
    at(1100, true, false);
    at(2300, true, true);
    run(0, 2200);
    TEST_ASSERT_EQUAL_UINT(1, fake_cc1101.stx_count);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, app.sensor.phase);
    fake_cc1101.suppress_gdo = false;
    run(2201, 3200);
    TEST_ASSERT_EQUAL_UINT(2, fake_cc1101.stx_count);
    TEST_ASSERT_TRUE(fake_cc1101.stx_tick[1] > 2300);
    TEST_ASSERT_EQUAL_UINT8(SENSOR_REED_OPEN, reed_of(fake_cc1101.sent[1]));
}

static void test_SWR027_no_acknowledgement_window_and_prompt_sleep(void)
{
    unsigned boot_opcodes;
    unsigned index;
    start();
    at(1100, true, false);
    run(0, 1000);
    boot_opcodes = fake_cc1101.opcode_count;
    run(1001, 1500);
    TEST_ASSERT_EQUAL_UINT(1, fake_cc1101.stx_count);
    TEST_ASSERT_TRUE(fake_cc1101.opcode_count > boot_opcodes);
    for (index = boot_opcodes; index < fake_cc1101.opcode_count; ++index) {
        uint8_t opcode = fake_cc1101.opcodes[index];
        TEST_ASSERT_NOT_EQUAL(0x34, opcode);
        TEST_ASSERT_NOT_EQUAL(0x3a, opcode);
        TEST_ASSERT_NOT_EQUAL(0xbf, opcode);
        TEST_ASSERT_NOT_EQUAL(0xff, opcode);
    }
    TEST_ASSERT_EQUAL_UINT8(0x39, fake_cc1101.opcodes[fake_cc1101.opcode_count - 1]);
    TEST_ASSERT_TRUE(fake_cc1101.sleep_tick - fake_cc1101.stx_tick[0] <= 20);
    TEST_ASSERT_TRUE(led_at_sleep);
    TEST_ASSERT_TRUE(app.radio.asleep);
}

static void test_SWR031_diagnostics_use_the_immutable_packet_once_per_attempt(void)
{
    char expected[VALIDATION_LOG_CAPACITY];
    debug_mode = true;
    start();
    at(1100, true, false);
    at(1130, true, true);
    at(1140, true, false);
    at(1150, false, false);
    at(1180, false, true);
    run(0, 1600);
    TEST_ASSERT_EQUAL_UINT(1, fake_cc1101.stx_count);
    TEST_ASSERT_EQUAL_UINT(1, log_count);
    TEST_ASSERT_EQUAL_MEMORY(fake_cc1101.sent[0], started_packet, sizeof(started_packet));
    (void)snprintf(expected, sizeof(expected), "LOG:TX:%02X%02X%02X%02X%02X:EVENT=REED_CLOSED\n",
                   fake_cc1101.sent[0][0], fake_cc1101.sent[0][1], fake_cc1101.sent[0][2],
                   fake_cc1101.sent[0][3], fake_cc1101.sent[0][4]);
    TEST_ASSERT_EQUAL_STRING(expected, log_line);
}

static void test_SWR031_diagnostic_marks_attempts_not_adc_failures(void)
{
    debug_mode = true;
    start();
    battery_fail = true;
    at(1100, true, false);
    run(0, 1600);
    TEST_ASSERT_EQUAL_UINT(1, samples);
    TEST_ASSERT_EQUAL_UINT(0, log_count);
    TEST_ASSERT_EQUAL_UINT(0, fake_cc1101.stx_count);
    setUp();
    debug_mode = true;
    start();
    fake_cc1101.fail_fifo_load = 1;
    at(1100, true, false);
    run(0, 2000);
    TEST_ASSERT_EQUAL_UINT(1, log_count);
    TEST_ASSERT_EQUAL_UINT(0, fake_cc1101.stx_count);
    TEST_ASSERT_EQUAL_UINT(1, fake_cc1101.fifo_loads);
}

static void inject_by_phase(void)
{
    unsigned cls;
    if (app.sensor.phase == SENSOR_STARTUP) {
        cls = 0;
    } else if (app.sensor.phase == SENSOR_BATTERY) {
        cls = 1;
    } else if (app.sensor.phase == SENSOR_TRANSMITTING) {
        cls = radio_activity(&app.radio) != RADIO_IDLE ? 2u : 3u;
    } else {
        return;
    }
    if (hits[cls] < 2) {
        ++hits[cls];
        fake_sensor_contact(true, !fake_sensor.inputs.reed.high);
        fake_sensor_contact(false, hits[cls] == 1 ? false : true);
    }
}

static void test_SWR029_sleep_race_in_each_busy_phase_is_discarded(void)
{
    unsigned cls;
    start();
    battery_delay = 3;
    fake_sensor.sleep_hook = inject_by_phase;
    at(1100, true, false);
    run(0, 6000);
    for (cls = 0; cls < 4; ++cls) {
        TEST_ASSERT_TRUE(hits[cls] >= 1);
    }
    TEST_ASSERT_EQUAL_UINT(1, fake_cc1101.stx_count);
    TEST_ASSERT_EQUAL_UINT(1, samples);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, app.sensor.phase);
    TEST_ASSERT_FALSE(app.sensor.reed.pending);
    TEST_ASSERT_FALSE(app.sensor.button.pending);
    TEST_ASSERT_EQUAL_UINT8(SENSOR_REED_CLOSED_EVENT, app.sensor.cause);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR021_SWR022_button_command_takes_same_cycle_reed_change);
    RUN_TEST(test_SWR029_busy_activity_discarded_then_rearm_accepts_fresh_press);
    RUN_TEST(test_SWR025_ADC_failure_sends_nothing_and_next_event_works);
    RUN_TEST(test_SWR027_SWR032_failed_pair_is_not_resent_and_busy_press_is_dropped);
    RUN_TEST(test_SWR027_SWR032_uncertain_transmit_is_never_resent);
    RUN_TEST(test_SWR027_no_acknowledgement_window_and_prompt_sleep);
    RUN_TEST(test_SWR031_diagnostics_use_the_immutable_packet_once_per_attempt);
    RUN_TEST(test_SWR031_diagnostic_marks_attempts_not_adc_failures);
    RUN_TEST(test_SWR029_sleep_race_in_each_busy_phase_is_discarded);
    return UNITY_END();
}
