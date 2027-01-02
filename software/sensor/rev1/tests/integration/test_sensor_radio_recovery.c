#include "app/radio.h"
#include "app/sensor.h"
#include "fake_sensor.h"
#include "unity.h"
#include <string.h>

typedef enum {
    FAULT_NONE,
    FAULT_FIFO_SPI_ERROR,
    FAULT_FIFO_STALL,
    FAULT_NO_GDO
} Fault;

static Radio radio;
static Sensor sensor;
static uint8_t registers[47];
static uint8_t fifo[SENSOR_PACKET_SIZE];
static Fault fault;
static unsigned samples;
static unsigned transmissions;
static unsigned fifo_loads;
static unsigned activity_after_finish;
static uint32_t fault_tick;
static uint32_t stx_tick;
static uint32_t finished_tick;

void setUp(void)
{
    fake_sensor_reset();
    memset(registers, 0, sizeof(registers));
    registers[41] = 0x59;
    registers[42] = 0x7f;
    registers[43] = 0x3f;
    fault = FAULT_NONE;
    samples = 0;
    transmissions = 0;
    fifo_loads = 0;
    activity_after_finish = 0;
    fault_tick = 0;
    stx_tick = 0;
    finished_tick = 0;
    radio_init(&radio, 0);
    sensor_init(&sensor, 0x12345678UL, 0);
}

void tearDown(void)
{
    TEST_ASSERT_FALSE(fake_sensor.trace_overflow);
}

static void reply(void)
{
    PlatformResult result = PLATFORM_DONE;
    TEST_ASSERT_TRUE(fake_sensor.selected);
    TEST_ASSERT_FALSE(fake_sensor.battery_active);
    memset(fake_sensor.spi_reply, 0, sizeof(fake_sensor.spi_reply));
    switch (fake_sensor.spi_transmit[0]) {
    case 0x30: break;
    case 0x40: memcpy(registers, fake_sensor.spi_transmit + 1, 41); break;
    case 0x6c: memcpy(registers + 44, fake_sensor.spi_transmit + 1, 3); break;
    case 0xc0: memcpy(fake_sensor.spi_reply + 1, registers, sizeof(registers)); break;
    case 0x3e: break;
    case 0xbe: fake_sensor.spi_reply[1] = 0x50; break;
    case 0x3d: break;
    case 0x7f:
        ++fifo_loads;
        memcpy(fifo, fake_sensor.spi_transmit + 1, sizeof(fifo));
        if (fifo_loads == 1 && (fault == FAULT_FIFO_SPI_ERROR || fault == FAULT_FIFO_STALL)) {
            fault_tick = fake_sensor.inputs.tick;
            fake_sensor.ready = fault != FAULT_FIFO_STALL;
            result = PLATFORM_ERROR;
        }
        break;
    case 0x35:
        TEST_ASSERT_EQUAL_MEMORY(sensor.packet, fifo, sizeof(fifo));
        ++transmissions;
        stx_tick = fake_sensor.inputs.tick;
        if (fault != FAULT_NO_GDO) {
            fake_sensor_gdo(true);
            fake_sensor_gdo(false);
        }
        break;
    case 0xf5: fake_sensor.spi_reply[1] = 1; break;
    case 0xfa:
    case 0x39: break;
    default: TEST_FAIL_MESSAGE("Unexpected radio command"); break;
    }
    fake_sensor.spi_result = result;
}

static PlatformResult step(uint32_t tick, SensorAction *action)
{
    PlatformInputs inputs;
    PlatformResult result;
    size_t index;
    fake_sensor.trace_count = 0;
    fake_sensor.inputs.tick = tick;
    if (fake_sensor.spi_active) {
        reply();
    }
    platform_inputs_snapshot(&inputs);
    result = radio_poll(&radio, &inputs);
    *action = sensor_poll(&sensor, &inputs, result != PLATFORM_PENDING);
    for (index = 0; index < fake_sensor.trace_count; ++index) {
        FakeSensorAction traced = fake_sensor.trace[index].action;
        if (traced == FAKE_BATTERY_START) {
            ++samples;
        }
        if (finished_tick != 0 && (traced == FAKE_SPI_START || traced == FAKE_SELECT)) {
            ++activity_after_finish;
        }
    }
    if (*action == SENSOR_SEND_PACKET) {
        TEST_ASSERT_TRUE(radio_start(&radio, sensor.packet, tick));
    }
    return result;
}

static void run(uint32_t from, uint32_t to, bool allow_done)
{
    uint32_t tick;
    SensorAction action;
    for (tick = from; tick <= to; ++tick) {
        PlatformResult result = step(tick, &action);
        TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, action);
        TEST_ASSERT_TRUE(allow_done || result != PLATFORM_DONE);
        if (finished_tick == 0 && result != PLATFORM_PENDING) {
            finished_tick = tick;
        }
    }
}

static void boot(void)
{
    uint32_t tick;
    SensorAction action;
    for (tick = 0; tick <= 1000; ++tick) {
        TEST_ASSERT_NOT_EQUAL(PLATFORM_ERROR, step(tick, &action));
        TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, action);
    }
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_TRUE(radio.asleep);
    TEST_ASSERT_FALSE(fake_sensor.led);
}

static uint32_t send(uint32_t tick, bool reed_high, uint16_t sample)
{
    SensorAction action;
    fake_sensor.inputs.tick = tick;
    fake_sensor_contact(true, reed_high);
    TEST_ASSERT_NOT_EQUAL(PLATFORM_PENDING, step(tick, &action));
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, action);
    (void)step(tick + 20, &action);
    TEST_ASSERT_EQUAL(SENSOR_BATTERY, sensor.phase);
    fake_sensor.battery_result = PLATFORM_DONE;
    fake_sensor.battery_sample = sample;
    (void)step(tick + 21, &action);
    TEST_ASSERT_EQUAL(SENSOR_SEND_PACKET, action);
    TEST_ASSERT_TRUE(fake_sensor.led);
    return tick + 21;
}

static uint32_t run_until_fault(uint32_t from)
{
    uint32_t tick = from;
    while (fault_tick == 0 && tick < from + 200) {
        run(tick, tick, false);
        ++tick;
    }
    TEST_ASSERT_NOT_EQUAL(0, fault_tick);
    return tick;
}

static void fresh_event_transmits_once(uint32_t tick, bool reed_high)
{
    uint32_t sent;
    unsigned before_transmissions = transmissions;
    unsigned before_samples = samples;
    finished_tick = 0;
    fault = FAULT_NONE;
    fake_sensor.ready = true;
    sent = send(tick, reed_high, 3000);
    run(sent + 1, sent + 250, true);
    TEST_ASSERT_EQUAL_UINT32(before_samples + 1, samples);
    TEST_ASSERT_EQUAL_UINT32(before_transmissions + 1, transmissions);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_TRUE(radio.asleep);
    TEST_ASSERT_FALSE(radio.failed);
    TEST_ASSERT_FALSE(fake_sensor.led);
}

static void spi_error_recovers_while_led_is_active(void)
{
    uint32_t sent;
    uint32_t next;
    SensorAction action;
    boot();
    fault = FAULT_FIFO_SPI_ERROR;
    sent = send(1010, false, 1638);
    TEST_ASSERT_EQUAL_UINT32(1031, sent);
    next = run_until_fault(sent + 1);
    run(next, sent + 199, false);
    TEST_ASSERT_NOT_EQUAL(0, finished_tick);
    TEST_ASSERT_TRUE(finished_tick - fault_tick <= 100UL);
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, radio_poll(&radio, &fake_sensor.inputs));
    TEST_ASSERT_EQUAL(SENSOR_TRANSMITTING, sensor.phase);
    TEST_ASSERT_TRUE(fake_sensor.led);
    TEST_ASSERT_TRUE(radio.asleep);
    TEST_ASSERT_FALSE(fake_sensor.selected);
    TEST_ASSERT_FALSE(fake_sensor.reset_pins);
    TEST_ASSERT_FALSE(fake_sensor.spi_active);
    TEST_ASSERT_EQUAL_UINT32(1, fifo_loads);
    TEST_ASSERT_EQUAL_UINT32(0, transmissions);
    TEST_ASSERT_EQUAL_UINT32(0, activity_after_finish);
    (void)step(sent + 200, &action);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, action);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_FALSE(fake_sensor.led);
    run(sent + 201, sent + 300, true);
    TEST_ASSERT_EQUAL_UINT32(1, samples);
    TEST_ASSERT_EQUAL_UINT32(0, transmissions);
    TEST_ASSERT_EQUAL_UINT32(0, activity_after_finish);
    fresh_event_transmits_once(sent + 310, true);
    TEST_ASSERT_EQUAL_UINT32(2, fifo_loads);
}

static void stalled_cleanup_stops_at_budget_before_led_ends(void)
{
    uint32_t sent;
    uint32_t next;
    SensorAction action;
    boot();
    fault = FAULT_FIFO_STALL;
    sent = send(1010, false, 1638);
    next = run_until_fault(sent + 1);
    run(next, fault_tick + 99, false);
    TEST_ASSERT_EQUAL_UINT32(0, finished_tick);
    run(fault_tick + 100, fault_tick + 100, false);
    TEST_ASSERT_EQUAL_UINT32(fault_tick + 100, finished_tick);
    TEST_ASSERT_TRUE(finished_tick < sent + 200);
    TEST_ASSERT_EQUAL(SENSOR_TRANSMITTING, sensor.phase);
    TEST_ASSERT_TRUE(fake_sensor.led);
    TEST_ASSERT_FALSE(fake_sensor.selected);
    TEST_ASSERT_FALSE(fake_sensor.reset_pins);
    TEST_ASSERT_FALSE(fake_sensor.spi_active);
    TEST_ASSERT_FALSE(radio.recovering);
    run(finished_tick + 1, sent + 199, false);
    TEST_ASSERT_EQUAL(SENSOR_TRANSMITTING, sensor.phase);
    TEST_ASSERT_EQUAL_UINT32(0, activity_after_finish);
    TEST_ASSERT_EQUAL_UINT32(1, fifo_loads);
    TEST_ASSERT_EQUAL_UINT32(0, transmissions);
    (void)step(sent + 200, &action);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, action);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_FALSE(fake_sensor.led);
    fresh_event_transmits_once(sent + 310, true);
    TEST_ASSERT_EQUAL_UINT32(2, fifo_loads);
}

static void uncertain_transmit_is_never_resent_and_busy_input_is_dropped(void)
{
    uint32_t sent;
    uint32_t tick;
    SensorAction action;
    boot();
    fault = FAULT_NO_GDO;
    sent = send(1010, false, 1638);
    for (tick = sent + 1; tick < sent + 700 && finished_tick == 0; ++tick) {
        PlatformResult result = step(tick, &action);
        TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, action);
        TEST_ASSERT_NOT_EQUAL(PLATFORM_DONE, result);
        if (result != PLATFORM_PENDING) {
            finished_tick = tick;
        }
        if (tick == sent + 250) {
            TEST_ASSERT_EQUAL(SENSOR_TRANSMITTING, sensor.phase);
            TEST_ASSERT_FALSE(fake_sensor.led);
            fake_sensor_contact(true, true);
            fake_sensor_contact(false, false);
        } else if (tick == sent + 270) {
            fake_sensor_contact(false, true);
        }
    }
    TEST_ASSERT_NOT_EQUAL(0, finished_tick);
    TEST_ASSERT_TRUE(finished_tick >= stx_tick + 299);
    TEST_ASSERT_TRUE(finished_tick <= stx_tick + 299 + 100);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_TRUE(radio.asleep);
    TEST_ASSERT_FALSE(fake_sensor.selected);
    TEST_ASSERT_FALSE(fake_sensor.reset_pins);
    run(finished_tick + 1, finished_tick + 150, true);
    TEST_ASSERT_EQUAL_UINT32(1, samples);
    TEST_ASSERT_EQUAL_UINT32(1, transmissions);
    TEST_ASSERT_EQUAL_UINT32(1, fifo_loads);
    TEST_ASSERT_EQUAL_UINT32(0, activity_after_finish);
    fresh_event_transmits_once(finished_tick + 200, false);
    TEST_ASSERT_EQUAL_UINT32(2, transmissions);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(spi_error_recovers_while_led_is_active);
    RUN_TEST(stalled_cleanup_stops_at_budget_before_led_ends);
    RUN_TEST(uncertain_transmit_is_never_resent_and_busy_input_is_dropped);
    return UNITY_END();
}
