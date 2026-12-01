#include "app/radio.h"
#include "app/sensor.h"
#include "fake_sensor.h"
#include "unity.h"
#include <string.h>

static Radio radio;
static Sensor sensor;
static uint8_t registers[47];
static uint8_t fifo[SENSOR_PACKET_SIZE];
static unsigned samples;
static unsigned transmissions;

void setUp(void)
{
    fake_sensor_reset();
    memset(registers, 0, sizeof(registers));
    registers[41] = 0x59;
    registers[42] = 0x7f;
    registers[43] = 0x3f;
    samples = 0;
    transmissions = 0;
    radio_init(&radio, 0);
    sensor_init(&sensor, 0x12345678UL, 0);
}

void tearDown(void)
{
    TEST_ASSERT_FALSE(fake_sensor.trace_overflow);
}

static void reply(void)
{
    uint8_t opcode = fake_sensor.spi_transmit[0];
    TEST_ASSERT_TRUE(fake_sensor.selected);
    TEST_ASSERT_FALSE(fake_sensor.battery_active);
    memset(fake_sensor.spi_reply, 0, sizeof(fake_sensor.spi_reply));
    switch (opcode) {
    case 0x30: break;
    case 0x40: memcpy(registers, fake_sensor.spi_transmit + 1, 41); break;
    case 0x6c: memcpy(registers + 44, fake_sensor.spi_transmit + 1, 3); break;
    case 0xc0: memcpy(fake_sensor.spi_reply + 1, registers, sizeof(registers)); break;
    case 0x3e: TEST_ASSERT_EQUAL_UINT8(0x50, fake_sensor.spi_transmit[1]); break;
    case 0xbe: fake_sensor.spi_reply[1] = 0x50; break;
    case 0x3d: break;
    case 0x7f: memcpy(fifo, fake_sensor.spi_transmit + 1, sizeof(fifo)); break;
    case 0x35:
        TEST_ASSERT_EQUAL_MEMORY(sensor.packet, fifo, sizeof(fifo));
        ++transmissions;
        fake_sensor_gdo(true);
        fake_sensor_gdo(false);
        break;
    case 0xf5: fake_sensor.spi_reply[1] = 1; break;
    case 0xfa:
    case 0x39: break;
    default: TEST_FAIL_MESSAGE("Unexpected radio command"); break;
    }
    fake_sensor.spi_result = PLATFORM_DONE;
}

static SensorAction step(uint32_t tick)
{
    PlatformInputs inputs;
    PlatformResult result;
    SensorAction action;
    size_t index;
    fake_sensor.trace_count = 0;
    fake_sensor.inputs.tick = tick;
    if (fake_sensor.spi_active) {
        reply();
    }
    platform_inputs_snapshot(&inputs);
    result = radio_poll(&radio, &inputs);
    TEST_ASSERT_NOT_EQUAL(PLATFORM_ERROR, result);
    action = sensor_poll(&sensor, &inputs, result == PLATFORM_DONE);
    for (index = 0; index < fake_sensor.trace_count; ++index) {
        if (fake_sensor.trace[index].action == FAKE_BATTERY_START) {
            TEST_ASSERT_TRUE(radio.asleep);
            TEST_ASSERT_FALSE(fake_sensor.led);
            TEST_ASSERT_FALSE(fake_sensor.selected);
            ++samples;
        }
    }
    if (action == SENSOR_SEND_PACKET) {
        TEST_ASSERT_FALSE(fake_sensor.battery_active);
        TEST_ASSERT_TRUE(radio.asleep);
        TEST_ASSERT_TRUE(fake_sensor.led);
        TEST_ASSERT_TRUE(radio_start(&radio, sensor.packet, tick));
    }
    return action;
}

static void boot(void)
{
    uint32_t tick;
    for (tick = 0; tick <= 1000; ++tick) {
        TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, step(tick));
    }
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    TEST_ASSERT_TRUE(radio.asleep);
    TEST_ASSERT_FALSE(fake_sensor.led);
    TEST_ASSERT_EQUAL_UINT32(0, samples);
    TEST_ASSERT_EQUAL_UINT32(0, transmissions);
}

static void event(uint32_t tick, bool high)
{
    fake_sensor.inputs.tick = tick;
    fake_sensor_contact(true, high);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, step(tick));
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, step(tick + 20));
    TEST_ASSERT_EQUAL(SENSOR_BATTERY, sensor.phase);
}

static void fresh_sample_before_each_transmission(void)
{
    uint32_t tick;
    const uint8_t first[] = {0x12, 0x34, 0x56, 0x78, 0x2d};
    const uint8_t second[] = {0x12, 0x34, 0x56, 0x78, 0x10};
    boot();
    event(1010, false);
    TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, step(1039));
    fake_sensor.battery_result = PLATFORM_DONE;
    fake_sensor.battery_sample = 1638;
    TEST_ASSERT_EQUAL(SENSOR_SEND_PACKET, step(1040));
    for (tick = 1041; tick <= 1240; ++tick) {
        TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, step(tick));
    }
    TEST_ASSERT_EQUAL_MEMORY(first, fifo, sizeof(first));
    TEST_ASSERT_EQUAL_UINT32(1, transmissions);
    TEST_ASSERT_EQUAL(SENSOR_IDLE, sensor.phase);
    fake_sensor.battery_result = PLATFORM_PENDING;
    event(1250, true);
    fake_sensor.battery_result = PLATFORM_DONE;
    fake_sensor.battery_sample = 3000;
    TEST_ASSERT_EQUAL(SENSOR_SEND_PACKET, step(1275));
    for (tick = 1276; tick <= 1475; ++tick) {
        TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, step(tick));
    }
    TEST_ASSERT_EQUAL_MEMORY(second, fifo, sizeof(second));
    TEST_ASSERT_EQUAL_UINT32(2, samples);
    TEST_ASSERT_EQUAL_UINT32(2, transmissions);
    TEST_ASSERT_TRUE(radio.asleep);
}

static void battery_failure_never_wakes_radio(void)
{
    unsigned scenario;
    for (scenario = 0; scenario < 4; ++scenario) {
        setUp();
        boot();
        event(1010, false);
        fake_sensor.battery_result = scenario == 0 ? PLATFORM_PENDING : PLATFORM_DONE;
        fake_sensor.battery_sample = scenario == 1 ? 0 : (scenario == 2 ? 4096 : 1638);
        TEST_ASSERT_EQUAL(SENSOR_BATTERY_ERROR, step(scenario == 3 ? 1041 : 1040));
        TEST_ASSERT_EQUAL(SENSOR_NO_ACTION, step(2000));
        TEST_ASSERT_EQUAL_UINT32(1, samples);
        TEST_ASSERT_EQUAL_UINT32(0, transmissions);
        TEST_ASSERT_TRUE(radio.asleep);
        TEST_ASSERT_FALSE(fake_sensor.selected);
        TEST_ASSERT_FALSE(fake_sensor.battery_active);
        TEST_ASSERT_FALSE(fake_sensor.led);
        tearDown();
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(fresh_sample_before_each_transmission);
    RUN_TEST(battery_failure_never_wakes_radio);
    return UNITY_END();
}