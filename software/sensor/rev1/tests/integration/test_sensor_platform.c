#include "unity.h"
#include "fake_sensor.h"

void setUp(void) { fake_sensor_reset(); }
void tearDown(void) { TEST_ASSERT_FALSE(fake_sensor.trace_overflow); }

static void inject_contact(void)
{
    fake_sensor_contact(true, false);
}

static void test_SWR019_SWR029_snapshots_and_sleep_races(void)
{
    PlatformInputs observed;
    TEST_ASSERT_TRUE(platform_sensor_init());
    platform_inputs_snapshot(&observed);
    TEST_ASSERT_TRUE(platform_sensor_sleep(&observed, false));
    fake_sensor.sleep_hook = inject_contact;
    TEST_ASSERT_FALSE(platform_sensor_sleep(&observed, false));
    fake_sensor.sleep_hook = NULL;
    fake_sensor.rearm_hook = inject_contact;
    platform_inputs_rearm(&observed);
    TEST_ASSERT_FALSE(platform_sensor_sleep(&observed, false));
    fake_sensor.rearm_hook = NULL;
    platform_inputs_snapshot(&observed);
    ++fake_sensor.inputs.tick;
    TEST_ASSERT_FALSE(platform_sensor_sleep(&observed, true));
    platform_inputs_snapshot(&observed);
    TEST_ASSERT_TRUE(platform_sensor_sleep(&observed, true));
    fake_sensor_gdo(true);
    fake_sensor_gdo(false);
    TEST_ASSERT_FALSE(platform_sensor_sleep(&observed, false));
    platform_inputs_snapshot(&observed);
    TEST_ASSERT_EQUAL_UINT16(1, observed.gdo_rises);
    TEST_ASSERT_EQUAL_UINT16(1, observed.gdo_falls);
}

static void test_SWR023_uid_extent(void)
{
    uint8_t index;
    uint8_t value = 99;
    for (index = 0; index < PLATFORM_UID_LENGTH; ++index) {
        fake_sensor.uid[index] = index;
        TEST_ASSERT_TRUE(platform_uid_read(index, &value));
        TEST_ASSERT_EQUAL_UINT8(index, value);
        TEST_ASSERT_EQUAL_UINT8(1, fake_sensor.uid_reads[index]);
    }
    TEST_ASSERT_FALSE(platform_uid_read(12, &value));
    TEST_ASSERT_FALSE(platform_uid_read(255, &value));
    TEST_ASSERT_FALSE(platform_uid_read(0, NULL));
    TEST_ASSERT_EQUAL_UINT8(11, value);
}

static void test_SWR025_battery_and_LED_contract(void)
{
    uint16_t sample = 0;
    platform_led_set(false);
    TEST_ASSERT_TRUE(platform_battery_start(10));
    TEST_ASSERT_FALSE(platform_battery_start(11));
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, platform_battery_poll(11, &sample));
    TEST_ASSERT_EQUAL_UINT32(10, fake_sensor.battery_started);
    fake_sensor.battery_sample = 1638;
    fake_sensor.battery_result = PLATFORM_DONE;
    TEST_ASSERT_EQUAL(PLATFORM_DONE, platform_battery_poll(12, &sample));
    TEST_ASSERT_EQUAL_UINT16(1638, sample);
    platform_led_set(true);
    TEST_ASSERT_TRUE(fake_sensor.led);
    TEST_ASSERT_TRUE(platform_battery_start(13));
    platform_battery_cancel();
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, platform_battery_poll(14, &sample));
}

static void test_SWR026_SPI_buffers_and_cancellation(void)
{
    uint8_t transmit[3] = {0x7f, 0x12, 0x34};
    uint8_t receive[3] = {0, 0, 0};
    platform_radio_select(true);
    TEST_ASSERT_TRUE(fake_sensor.selected);
    TEST_ASSERT_TRUE(platform_radio_ready());
    TEST_ASSERT_FALSE(platform_spi_start(transmit, receive, 0, 10));
    TEST_ASSERT_FALSE(platform_spi_start(transmit, receive, 49, 10));
    TEST_ASSERT_TRUE(platform_spi_start(transmit, receive, 3, 10));
    TEST_ASSERT_FALSE(platform_spi_start(transmit, receive, 3, 11));
    TEST_ASSERT_EQUAL(PLATFORM_PENDING, platform_spi_poll(11));
    TEST_ASSERT_EQUAL_UINT32(10, fake_sensor.spi_started);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(transmit, fake_sensor.spi_transmit, 3);
    fake_sensor.spi_reply[0] = 0x80;
    fake_sensor.spi_result = PLATFORM_DONE;
    TEST_ASSERT_EQUAL(PLATFORM_DONE, platform_spi_poll(12));
    TEST_ASSERT_EQUAL_UINT8(0x80, receive[0]);
    TEST_ASSERT_TRUE(platform_spi_start(transmit, receive, 3, 13));
    platform_spi_cancel();
    TEST_ASSERT_EQUAL(PLATFORM_ERROR, platform_spi_poll(14));
    platform_radio_select(false);
    TEST_ASSERT_FALSE(fake_sensor.selected);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR019_SWR029_snapshots_and_sleep_races);
    RUN_TEST(test_SWR023_uid_extent);
    RUN_TEST(test_SWR025_battery_and_LED_contract);
    RUN_TEST(test_SWR026_SPI_buffers_and_cancellation);
    return UNITY_END();
}