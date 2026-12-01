#include "app/sensor_app.h"
#include "fake_sensor.h"
#include "unity.h"
#include <string.h>

static SensorApp app;
static uint8_t registers[47];
static uint8_t fifo[SENSOR_PACKET_SIZE];
static unsigned samples;
static unsigned transmissions;
static unsigned waits;
static unsigned halts;
static unsigned refused;
static unsigned poll_steps;
static unsigned injections;

void setUp(void)
{
    fake_sensor_reset();
    memset(registers, 0, sizeof(registers));
    registers[41] = 0x59;
    registers[42] = 0x7f;
    registers[43] = 0x3f;
    samples = 0;
    transmissions = 0;
    waits = 0;
    halts = 0;
    refused = 0;
    poll_steps = 0;
    injections = 0;
    fake_sensor.battery_result = PLATFORM_DONE;
    fake_sensor.battery_sample = 1638;
    sensor_app_init(&app, 0x12345678UL, 0);
}

void tearDown(void)
{
    TEST_ASSERT_FALSE(fake_sensor.trace_overflow);
}

static void reply(void)
{
    memset(fake_sensor.spi_reply, 0, sizeof(fake_sensor.spi_reply));
    switch (fake_sensor.spi_transmit[0]) {
    case 0x30: break;
    case 0x40: memcpy(registers, fake_sensor.spi_transmit + 1, 41); break;
    case 0x6c: memcpy(registers + 44, fake_sensor.spi_transmit + 1, 3); break;
    case 0xc0: memcpy(fake_sensor.spi_reply + 1, registers, sizeof(registers)); break;
    case 0xbe: fake_sensor.spi_reply[1] = 0x50; break;
    case 0x7f: memcpy(fifo, fake_sensor.spi_transmit + 1, sizeof(fifo)); break;
    case 0x35:
        TEST_ASSERT_EQUAL_MEMORY(app.sensor.packet, fifo, sizeof(fifo));
        ++transmissions;
        fake_sensor_gdo(true);
        fake_sensor_gdo(false);
        break;
    case 0xf5: fake_sensor.spi_reply[1] = 1; break;
    case 0x3e:
    case 0x3d:
    case 0xfa:
    case 0x39: break;
    default: TEST_FAIL_MESSAGE("Unexpected radio command"); break;
    }
    fake_sensor.spi_result = PLATFORM_DONE;
}

static void step(uint32_t tick)
{
    size_t index;
    unsigned step_sleeps = 0;
    fake_sensor.trace_count = 0;
    fake_sensor.inputs.tick = tick;
    if (fake_sensor.spi_active) {
        reply();
    }
    sensor_app_step(&app, true);
    if (radio_activity(&app.radio) == RADIO_POLL) {
        ++poll_steps;
    }
    for (index = 0; index < fake_sensor.trace_count; ++index) {
        FakeSensorAction action = fake_sensor.trace[index].action;
        if (action == FAKE_BATTERY_START) {
            ++samples;
        } else if (action == FAKE_WAIT || action == FAKE_HALT) {
            ++step_sleeps;
            TEST_ASSERT_NOT_EQUAL(RADIO_POLL, radio_activity(&app.radio));
            if (action == FAKE_WAIT) {
                ++waits;
            } else {
                ++halts;
                TEST_ASSERT_EQUAL(SENSOR_IDLE, app.sensor.phase);
                TEST_ASSERT_EQUAL(RADIO_IDLE, radio_activity(&app.radio));
                TEST_ASSERT_FALSE(sensor_timed(&app.sensor));
            }
        }
    }
    if (step_sleeps == 0 && radio_activity(&app.radio) != RADIO_POLL) {
        ++refused;
    }
    TEST_ASSERT_TRUE(step_sleeps <= 1);
}

static uint32_t run(uint32_t from, uint32_t to)
{
    uint32_t tick;
    for (tick = from; tick <= to; ++tick) {
        step(tick);
    }
    return to + 1;
}

static uint32_t boot(void)
{
    uint32_t next = run(0, 1000);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, app.sensor.phase);
    TEST_ASSERT_TRUE(app.radio.asleep);
    TEST_ASSERT_TRUE(waits > 0);
    TEST_ASSERT_TRUE(poll_steps > 0);
    TEST_ASSERT_EQUAL_UINT32(1, halts);
    TEST_ASSERT_EQUAL_UINT32(0, samples);
    return next;
}

static void inject_reed_once(void)
{
    if (injections == 0) {
        ++injections;
        fake_sensor_contact(true, false);
    }
}

static void inject_while_busy(void)
{
    if (app.sensor.phase == SENSOR_TRANSMITTING && injections < 4) {
        ++injections;
        fake_sensor_contact(true, injections % 2 == 0);
        fake_sensor_contact(false, injections % 2 == 0);
    }
}

static void quiet_idle_halts_timed_work_waits(void)
{
    uint32_t tick = boot();
    unsigned before = halts;
    run(tick, tick + 50);
    TEST_ASSERT_EQUAL_UINT32(before + 51, halts);
    TEST_ASSERT_EQUAL_UINT32(0, samples);
    TEST_ASSERT_EQUAL_UINT32(0, transmissions);
}

static void idle_edge_at_sleep_boundary_is_preserved(void)
{
    uint32_t tick = boot();
    unsigned before_halts = halts;
    unsigned before_refused = refused;
    fake_sensor.sleep_hook = inject_reed_once;
    step(tick);
    TEST_ASSERT_EQUAL_UINT32(1, injections);
    TEST_ASSERT_EQUAL_UINT32(before_halts, halts);
    TEST_ASSERT_EQUAL_UINT32(before_refused + 1, refused);
    step(tick + 1);
    TEST_ASSERT_TRUE(app.sensor.reed.pending);
    run(tick + 2, tick + 400);
    TEST_ASSERT_EQUAL_UINT32(1, samples);
    TEST_ASSERT_EQUAL_UINT32(1, transmissions);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, app.sensor.phase);
    TEST_ASSERT_TRUE(app.radio.asleep);
    TEST_ASSERT_TRUE(halts > before_halts);
}

static void busy_time_activity_is_discarded_without_replay(void)
{
    uint32_t tick = boot();
    fake_sensor.sleep_hook = inject_reed_once;
    step(tick);
    fake_sensor.sleep_hook = inject_while_busy;
    injections = 0;
    run(tick + 1, tick + 600);
    TEST_ASSERT_EQUAL_UINT32(4, injections);
    TEST_ASSERT_EQUAL_UINT32(1, samples);
    TEST_ASSERT_EQUAL_UINT32(1, transmissions);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, app.sensor.phase);
    TEST_ASSERT_FALSE(app.sensor.reed.pending);
    TEST_ASSERT_FALSE(app.sensor.button.pending);
    run(tick + 601, tick + 800);
    TEST_ASSERT_EQUAL_UINT32(1, samples);
    TEST_ASSERT_EQUAL_UINT32(1, transmissions);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(quiet_idle_halts_timed_work_waits);
    RUN_TEST(idle_edge_at_sleep_boundary_is_preserved);
    RUN_TEST(busy_time_activity_is_discarded_without_replay);
    return UNITY_END();
}
