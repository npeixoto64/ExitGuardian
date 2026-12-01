#include "app/radio.h"
#include "fake_sensor.h"
#include "unity.h"
#include <string.h>

static Radio radio;
static uint8_t registers[47];
static uint8_t power;
static uint8_t fifo[5];
static uint8_t marc;
static uint8_t txbytes;
static unsigned reset_count;
static unsigned tx_count;
static unsigned sleep_count;
static unsigned read_count;
static bool corrupt_config;
static bool corrupt_power;
static bool alternating;
static uint32_t now;
static const uint8_t packet[5] = {0x12, 0x34, 0x56, 0x78, 0x2c};

void setUp(void)
{
    fake_sensor_reset();
    memset(registers, 0, sizeof(registers));
    memset(fifo, 0, sizeof(fifo));
    power = 0;
    marc = 1;
    txbytes = 0;
    reset_count = 0;
    tx_count = 0;
    sleep_count = 0;
    read_count = 0;
    corrupt_config = false;
    corrupt_power = false;
    alternating = false;
    now = 0;
}

void tearDown(void)
{
}

static PlatformResult poll_at(uint32_t tick)
{
    fake_sensor.inputs.tick = tick;
    return radio_poll(&radio, &fake_sensor.inputs);
}

static void check_frame(uint8_t command)
{
    uint8_t length;
    uint8_t index;
    switch (command) {
    case 0x30:
    case 0x3d:
    case 0x35:
    case 0x39: length = 1; break;
    case 0x40: length = 42; break;
    case 0x6c: length = 4; break;
    case 0xc0: length = 48; break;
    case 0x3e:
    case 0xbe:
    case 0xf5:
    case 0xfa: length = 2; break;
    case 0x7f: length = 6; break;
    default: TEST_FAIL_MESSAGE("Unexpected SPI opcode"); return;
    }
    TEST_ASSERT_EQUAL_UINT8(length, fake_sensor.spi_length);
    if ((command & 0x80) != 0) {
        for (index = 1; index < length; ++index) {
            TEST_ASSERT_EQUAL_UINT8(0, fake_sensor.spi_transmit[index]);
        }
    }
}

static void reply(void)
{
    uint8_t command = fake_sensor.spi_transmit[0];
    TEST_ASSERT_TRUE(fake_sensor.selected);
    TEST_ASSERT_FALSE(fake_sensor.reset_pins);
    check_frame(command);
    memset(fake_sensor.spi_reply, 0, sizeof(fake_sensor.spi_reply));
    switch (command) {
    case 0x30:
        ++reset_count;
        memset(registers, 0, sizeof(registers));
        registers[41] = 0x59;
        registers[42] = 0x7f;
        registers[43] = 0x3f;
        memset(fifo, 0, sizeof(fifo));
        break;
    case 0x40:
        TEST_ASSERT_EQUAL_UINT8(42, fake_sensor.spi_length);
        memcpy(registers, fake_sensor.spi_transmit + 1, 41);
        break;
    case 0x6c:
        TEST_ASSERT_EQUAL_UINT8(4, fake_sensor.spi_length);
        memcpy(registers + 44, fake_sensor.spi_transmit + 1, 3);
        break;
    case 0xc0:
        TEST_ASSERT_EQUAL_UINT8(48, fake_sensor.spi_length);
        memcpy(fake_sensor.spi_reply + 1, registers, sizeof(registers));
        if (corrupt_config) {
            fake_sensor.spi_reply[7] ^= 1;
        }
        break;
    case 0x3e: power = fake_sensor.spi_transmit[1]; break;
    case 0xbe: fake_sensor.spi_reply[1] = corrupt_power ? (power ^ 1) : power; break;
    case 0x3d: break;
    case 0x7f:
        TEST_ASSERT_EQUAL_UINT8(6, fake_sensor.spi_length);
        memcpy(fifo, fake_sensor.spi_transmit + 1, sizeof(fifo));
        break;
    case 0x35:
        TEST_ASSERT_EQUAL_MEMORY(packet, fifo, sizeof(packet));
        TEST_ASSERT_EQUAL_UINT8(0x81, registers[44]);
        TEST_ASSERT_EQUAL_UINT8(0x35, registers[45]);
        TEST_ASSERT_EQUAL_UINT8(0x09, registers[46]);
        ++tx_count;
        break;
    case 0xf5:
        fake_sensor.spi_reply[1] = alternating ? (++read_count % 2 ? 1 : 0x13) : marc;
        break;
    case 0xfa: fake_sensor.spi_reply[1] = txbytes; break;
    case 0x39:
        ++sleep_count;
        registers[44] = 0x88;
        registers[45] = 0x31;
        registers[46] = 0x0b;
        break;
    default: TEST_FAIL_MESSAGE("Unexpected command or receive window"); break;
    }
    fake_sensor.spi_result = PLATFORM_DONE;
}

static PlatformResult step(void)
{
    if (fake_sensor.spi_active) {
        reply();
    }
    return poll_at(now);
}

static PlatformResult drain(void)
{
    unsigned attempt;
    PlatformResult result = PLATFORM_PENDING;
    for (attempt = 0; attempt < 160 && result == PLATFORM_PENDING; ++attempt) {
        ++now;
        result = step();
    }
    TEST_ASSERT_NOT_EQUAL(PLATFORM_PENDING, result);
    return result;
}

static void boot(void)
{
    radio_init(&radio, now);
    TEST_ASSERT_EQUAL(PLATFORM_DONE, drain());
    TEST_ASSERT_TRUE(radio.asleep);
    TEST_ASSERT_FALSE(fake_sensor.selected);
    TEST_ASSERT_FALSE(fake_sensor.reset_pins);
    TEST_ASSERT_EQUAL_UINT32(0, tx_count);
}

static void start_tx(void)
{
    unsigned attempt;
    TEST_ASSERT_TRUE(radio_start(&radio, packet, now));
    TEST_ASSERT_FALSE(radio_start(&radio, packet, now));
    for (attempt = 0; attempt < 80 && !radio.transmitting; ++attempt) {
        ++now;
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    }
    TEST_ASSERT_TRUE(radio.transmitting);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
}

static void edges(void)
{
    fake_sensor_gdo(true);
    fake_sensor_gdo(false);
}

static void reset_ready(void)
{
    radio_init(&radio, 0);
    TEST_ASSERT_TRUE(fake_sensor.reset_pins);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(0));
    TEST_ASSERT_TRUE(fake_sensor.selected);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(1));
    TEST_ASSERT_TRUE(fake_sensor.selected);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(2));
    TEST_ASSERT_FALSE(fake_sensor.selected);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(3));
    TEST_ASSERT_FALSE(fake_sensor.selected);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(4));
    TEST_ASSERT_TRUE(fake_sensor.selected);
}

static void configuration_and_reset(void)
{
    static const uint8_t expected[] = {
        0x2e, 0x2e, 0x06, 0x47, 0xd3, 0x91, 0x05, 0x00,
        0x44, 0x00, 0x00, 0x06, 0x00, 0x21, 0x67, 0x62,
        0xc5, 0x93, 0x13, 0xc2, 0xf8, 0x35, 0x07, 0x00,
        0x18, 0x16, 0x6c, 0x43, 0x40, 0x91, 0x87, 0x6b,
        0xfb, 0x56, 0x10, 0xe9, 0x2a, 0x00, 0x1f, 0x41,
        0x00, 0x59, 0x7f, 0x3f, 0x88, 0x31, 0x0b
    };
    boot();
    TEST_ASSERT_EQUAL_MEMORY(expected, registers, sizeof(expected));
    TEST_ASSERT_EQUAL_UINT8(0x50, power);
    TEST_ASSERT_EQUAL_UINT32(1, reset_count);
    TEST_ASSERT_EQUAL_UINT32(1, sleep_count);
}

static void ready_boundaries(void)
{
    uint32_t delay;
    for (delay = 9; delay <= 11; ++delay) {
        setUp();
        reset_ready();
        fake_sensor.ready = false;
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(5));
        fake_sensor.ready = true;
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(4 + delay));
        TEST_ASSERT_EQUAL(delay > 10, radio.recovering);
        TEST_ASSERT_EQUAL(delay <= 10, fake_sensor.spi_active);
    }
    setUp();
    reset_ready();
    fake_sensor.ready = false;
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(13));
    TEST_ASSERT_FALSE(radio.recovering);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(14));
    TEST_ASSERT_TRUE(radio.recovering);
    TEST_ASSERT_EQUAL_UINT32(14, radio.failure_started);
}

static void spi_boundaries(void)
{
    uint32_t delay;
    for (delay = 9; delay <= 11; ++delay) {
        setUp();
        reset_ready();
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(4));
        TEST_ASSERT_EQUAL_UINT8(0x30, fake_sensor.spi_transmit[0]);
        fake_sensor.spi_result = PLATFORM_DONE;
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(4 + delay));
        TEST_ASSERT_EQUAL(delay > 10, radio.recovering);
    }
    setUp();
    reset_ready();
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(4));
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(13));
    TEST_ASSERT_FALSE(radio.recovering);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(14));
    TEST_ASSERT_TRUE(radio.recovering);
}

static void full_packet_and_stale_events(void)
{
    uint8_t mutable_packet[5];
    unsigned attempt;
    boot();
    edges();
    memcpy(mutable_packet, packet, sizeof(packet));
    TEST_ASSERT_TRUE(radio_start(&radio, mutable_packet, now));
    memset(mutable_packet, 0, sizeof(mutable_packet));
    for (attempt = 0; attempt < 80 && !radio.transmitting; ++attempt) {
        ++now;
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    }
    TEST_ASSERT_TRUE(radio.transmitting);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    now = radio.tx_started + 200;
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    TEST_ASSERT_EQUAL_UINT32(1, sleep_count);
    fake_sensor_gdo(false);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    fake_sensor_gdo(true);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    fake_sensor_gdo(false);
    TEST_ASSERT_EQUAL(PLATFORM_DONE, drain());
    TEST_ASSERT_TRUE(radio.asleep);
    TEST_ASSERT_EQUAL_UINT32(1, tx_count);
    TEST_ASSERT_EQUAL_UINT32(2, sleep_count);
    TEST_ASSERT_FALSE(fake_sensor.selected);
}

static void missing_gdo_and_no_replay(void)
{
    boot();
    start_tx();
    now = radio.tx_started + 299;
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    TEST_ASSERT_FALSE(radio.recovering);
    now += 1;
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    TEST_ASSERT_TRUE(radio.recovering);
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, drain());
    TEST_ASSERT_TRUE(radio.asleep);
    TEST_ASSERT_EQUAL_UINT32(2, reset_count);
    now += 1000;
    edges();
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, step());
    TEST_ASSERT_EQUAL_UINT32(1, tx_count);
    start_tx();
    edges();
    TEST_ASSERT_EQUAL(PLATFORM_DONE, drain());
    TEST_ASSERT_EQUAL_UINT32(2, tx_count);
}

static void stable_status_and_underflow(void)
{
    boot();
    start_tx();
    edges();
    alternating = true;
    while ((uint32_t)(now - radio.tx_started) < 299UL) {
        ++now;
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
        TEST_ASSERT_FALSE(radio.recovering);
    }
    ++now;
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    TEST_ASSERT_TRUE(radio.recovering);
    alternating = false;
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, drain());
    start_tx();
    txbytes = 0x80;
    edges();
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, drain());
    TEST_ASSERT_EQUAL_UINT32(2, tx_count);
}

static void total_cleanup_budget(void)
{
    uint32_t offset;
    boot();
    start_tx();
    now = radio.tx_started + 300;
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    fake_sensor.ready = false;
    for (offset = 1; offset <= 99; ++offset) {
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(now + offset));
        TEST_ASSERT_EQUAL_UINT32(now, radio.failure_started);
    }
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, poll_at(now + 100));
    TEST_ASSERT_FALSE(fake_sensor.selected);
    TEST_ASSERT_FALSE(fake_sensor.reset_pins);
    TEST_ASSERT_FALSE(fake_sensor.spi_active);
    TEST_ASSERT_FALSE(radio.asleep);
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, poll_at(now + 101));
    fake_sensor.ready = true;
    now += 101;
    start_tx();
    edges();
    TEST_ASSERT_EQUAL(PLATFORM_DONE, drain());
    TEST_ASSERT_EQUAL_UINT32(2, tx_count);
}

static void readback_failure(void)
{
    corrupt_config = true;
    radio_init(&radio, now);
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, drain());
    TEST_ASSERT_FALSE(radio.asleep);
    TEST_ASSERT_EQUAL_UINT32(0, tx_count);
    corrupt_config = false;
    start_tx();
    edges();
    TEST_ASSERT_EQUAL(PLATFORM_DONE, drain());
}

static void wrap_and_late_completion(void)
{
    now = UINT32_MAX - 20UL;
    boot();
    start_tx();
    now = radio.tx_started + 301;
    edges();
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    TEST_ASSERT_TRUE(radio.recovering);
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, drain());
}

static void power_readback_failure(void)
{
    corrupt_power = true;
    radio_init(&radio, now);
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, drain());
    TEST_ASSERT_FALSE(radio.asleep);
    TEST_ASSERT_EQUAL_UINT32(0, tx_count);
    corrupt_power = false;
    start_tx();
    edges();
    TEST_ASSERT_EQUAL(PLATFORM_DONE, drain());
}

static void spi_failure_and_nested_cleanup(void)
{
    uint32_t failed_at;
    boot();
    start_tx();
    edges();
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    TEST_ASSERT_TRUE(fake_sensor.spi_active);
    fake_sensor.spi_result = PLATFORM_ERROR;
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(now));
    TEST_ASSERT_TRUE(radio.recovering);
    failed_at = radio.failure_started;
    fake_sensor.spi_result = PLATFORM_PENDING;
    while ((uint32_t)(now - failed_at) < 99UL) {
        ++now;
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(now));
        TEST_ASSERT_EQUAL_UINT32(failed_at, radio.failure_started);
    }
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, poll_at(failed_at + 100));
    TEST_ASSERT_FALSE(fake_sensor.spi_active);
    TEST_ASSERT_EQUAL_UINT32(1, tx_count);
}

static void complete_transfer_deadline(void)
{
    unsigned attempt;
    radio_init(&radio, now);
    for (attempt = 0; attempt < 30; ++attempt) {
        ++now;
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
        if (fake_sensor.spi_active && fake_sensor.spi_transmit[0] == 0x40) {
            break;
        }
    }
    TEST_ASSERT_EQUAL_UINT8(42, fake_sensor.spi_length);
    fake_sensor.spi_result = PLATFORM_PENDING;
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(now + 9));
    TEST_ASSERT_FALSE(radio.recovering);
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, poll_at(now + 10));
    TEST_ASSERT_TRUE(radio.recovering);
}

static void confirmation_at_deadline(void)
{
    unsigned attempt;
    unsigned byte_reads = 0;
    boot();
    start_tx();
    now = radio.tx_started + 290;
    edges();
    for (attempt = 0; attempt < 30 && byte_reads < 2; ++attempt) {
        if (fake_sensor.spi_active && fake_sensor.spi_transmit[0] == 0xfa) {
            ++byte_reads;
            if (byte_reads == 2) {
                break;
            }
        }
        TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    }
    TEST_ASSERT_EQUAL_UINT32(2, byte_reads);
    now = radio.tx_started + 300;
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, step());
    TEST_ASSERT_FALSE(radio.transmitting);
    TEST_ASSERT_FALSE(radio.recovering);
    TEST_ASSERT_EQUAL(PLATFORM_DONE, drain());
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(configuration_and_reset);
    RUN_TEST(ready_boundaries);
    RUN_TEST(spi_boundaries);
    RUN_TEST(full_packet_and_stale_events);
    RUN_TEST(missing_gdo_and_no_replay);
    RUN_TEST(stable_status_and_underflow);
    RUN_TEST(total_cleanup_budget);
    RUN_TEST(readback_failure);
    RUN_TEST(power_readback_failure);
    RUN_TEST(wrap_and_late_completion);
    RUN_TEST(spi_failure_and_nested_cleanup);
    RUN_TEST(complete_transfer_deadline);
    RUN_TEST(confirmation_at_deadline);
    return UNITY_END();
}