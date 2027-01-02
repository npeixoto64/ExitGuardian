#include "unity.h"
#include "app/identity.h"
#include "fake_sensor.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void setUp(void) { fake_sensor_reset(); }
void tearDown(void) {}

static void test_SWR023_standard_and_incremental_crc(void)
{
    const uint8_t bytes[] = "123456789";
    uint32_t incremental = 0xffffffffUL;
    uint8_t index;
    TEST_ASSERT_EQUAL_HEX32(0xcbf43926UL, identity_crc32(bytes, 9));
    TEST_ASSERT_EQUAL_HEX32(0, identity_crc32(bytes, 0));
    for (index = 0; index < 9; ++index) {
        incremental = identity_crc_update(incremental, bytes[index]);
    }
    TEST_ASSERT_EQUAL_HEX32(identity_crc32(bytes, 9), incremental ^ 0xffffffffUL);
}

static void test_SWR023_boot_reads_exactly_twelve_bytes(void)
{
    uint8_t index;
    uint32_t identity = 0;
    for (index = 0; index < PLATFORM_UID_LENGTH; ++index) {
        fake_sensor.uid[index] = index;
    }
    TEST_ASSERT_TRUE(identity_boot(&identity));
    TEST_ASSERT_EQUAL_HEX32(identity_crc32(fake_sensor.uid, 12), identity);
    TEST_ASSERT_EQUAL_UINT16(12, fake_sensor.uid_read_count);
    for (index = 0; index < PLATFORM_UID_LENGTH; ++index) {
        TEST_ASSERT_EQUAL_UINT8(1, fake_sensor.uid_reads[index]);
        TEST_ASSERT_EQUAL_UINT8(index, fake_sensor.uid_sequence[index]);
    }
    TEST_ASSERT_FALSE(identity_boot(NULL));
    memset(fake_sensor.uid_reads, 0xa5, sizeof(fake_sensor.uid_reads));
    fake_sensor.inputs.button.high = false;
    TEST_ASSERT_TRUE(identity_boot(&identity));
    TEST_ASSERT_EQUAL_HEX32(identity_crc32(fake_sensor.uid, 12), identity);
}

int main(int argc, char **argv)
{
    if (argc == 2) {
        uint8_t bytes[255];
        size_t length = strlen(argv[1]);
        size_t index;
        if (length % 2 != 0 || length / 2 > sizeof(bytes)) {
            return 2;
        }
        for (index = 0; index < length / 2; ++index) {
            char pair[3] = {argv[1][index * 2], argv[1][index * 2 + 1], '\0'};
            bytes[index] = (uint8_t)strtoul(pair, NULL, 16);
        }
        printf("%08lx\n", (unsigned long)identity_crc32(bytes, (uint8_t)(length / 2)));
        return 0;
    }
    UNITY_BEGIN();
    RUN_TEST(test_SWR023_standard_and_incremental_crc);
    RUN_TEST(test_SWR023_boot_reads_exactly_twelve_bytes);
    return UNITY_END();
}