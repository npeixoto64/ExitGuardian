#include "app/sensor.h"
#include "app/validation_log.h"
#include "unity.h"
#include <stdio.h>
#include <string.h>

static const uint8_t standard[SENSOR_PACKET_SIZE] = {0x12, 0x34, 0x56, 0x78, 0x2c};
static char uart_text[VALIDATION_LOG_CAPACITY * 2];
static unsigned uart_writes;
static bool uart_ok;

void setUp(void)
{
    memset(uart_text, 0, sizeof(uart_text));
    uart_writes = 0;
    uart_ok = true;
}

void tearDown(void) {}

bool platform_uart_write(const char *text)
{
    ++uart_writes;
    TEST_ASSERT_LESS_THAN(sizeof(uart_text), strlen(text));
    strcpy(uart_text, text);
    return uart_ok;
}

static const char *const causes[] = {"REED_OPEN", "REED_CLOSED", "SINGLE_PRESS",
                                     "DOUBLE_PRESS", "LONG_PRESS"};

static void test_SWR031_all_causes_exact_text_and_sensor_mapping(void)
{
    char line[VALIDATION_LOG_CAPACITY];
    uint8_t cause;
    TEST_ASSERT_EQUAL_UINT8(0, SENSOR_REED_OPEN_EVENT);
    TEST_ASSERT_EQUAL_UINT8(1, SENSOR_REED_CLOSED_EVENT);
    TEST_ASSERT_EQUAL_UINT8(2, SENSOR_SINGLE_EVENT);
    TEST_ASSERT_EQUAL_UINT8(3, SENSOR_DOUBLE_EVENT);
    TEST_ASSERT_EQUAL_UINT8(4, SENSOR_LONG_EVENT);
    for (cause = 0; cause < 5; ++cause) {
        char expected[VALIDATION_LOG_CAPACITY];
        size_t length;
        (void)snprintf(expected, sizeof(expected), "LOG:TX:123456782C:EVENT=%s\n", causes[cause]);
        length = validation_log_format(line, sizeof(line), standard, cause);
        TEST_ASSERT_EQUAL_UINT(strlen(expected), length);
        TEST_ASSERT_EQUAL_STRING(expected, line);
        TEST_ASSERT_EQUAL_PTR(line + length - 1, strchr(line, '\n'));
        TEST_ASSERT_NULL(strstr(line, "TEST"));
    }
}

static void test_SWR031_every_byte_value_is_two_uppercase_digits(void)
{
    unsigned position;
    unsigned value;
    for (position = 0; position < SENSOR_PACKET_SIZE; ++position) {
        for (value = 0; value < 256; ++value) {
            uint8_t packet[SENSOR_PACKET_SIZE] = {0x00, 0xff, 0x0a, 0xa0, 0x5c};
            char line[VALIDATION_LOG_CAPACITY];
            char expected[VALIDATION_LOG_CAPACITY];
            packet[position] = (uint8_t)value;
            (void)snprintf(expected, sizeof(expected), "LOG:TX:%02X%02X%02X%02X%02X:EVENT=REED_OPEN\n",
                           packet[0], packet[1], packet[2], packet[3], packet[4]);
            TEST_ASSERT_EQUAL_UINT(strlen(expected), validation_log_format(line, sizeof(line), packet, 0));
            TEST_ASSERT_EQUAL_STRING(expected, line);
        }
    }
}

static void test_SWR031_boundary_values(void)
{
    const uint8_t zero[SENSOR_PACKET_SIZE] = {0, 0, 0, 0, 0};
    const uint8_t maximum[SENSOR_PACKET_SIZE] = {0xff, 0xff, 0xff, 0xff, 0xff};
    char line[VALIDATION_LOG_CAPACITY];
    TEST_ASSERT_NOT_EQUAL(0, validation_log_format(line, sizeof(line), zero, 4));
    TEST_ASSERT_EQUAL_STRING("LOG:TX:0000000000:EVENT=LONG_PRESS\n", line);
    TEST_ASSERT_NOT_EQUAL(0, validation_log_format(line, sizeof(line), maximum, 3));
    TEST_ASSERT_EQUAL_STRING("LOG:TX:FFFFFFFFFF:EVENT=DOUBLE_PRESS\n", line);
}

static void test_SWR031_exact_capacity_boundary_and_no_overrun(void)
{
    uint8_t cause;
    for (cause = 0; cause < 5; ++cause) {
        char expected[VALIDATION_LOG_CAPACITY];
        size_t length;
        size_t capacity;
        (void)snprintf(expected, sizeof(expected), "LOG:TX:123456782C:EVENT=%s\n", causes[cause]);
        length = strlen(expected);
        for (capacity = 0; capacity <= length + 2; ++capacity) {
            char area[VALIDATION_LOG_CAPACITY + 8];
            char *buffer = area + 4;
            size_t result;
            memset(area, 0x5a, sizeof(area));
            result = validation_log_format(buffer, capacity, standard, cause);
            if (capacity <= length) {
                TEST_ASSERT_EQUAL_UINT(0, result);
                TEST_ASSERT_EACH_EQUAL_HEX8(0x5a, area, sizeof(area));
            } else {
                size_t index;
                TEST_ASSERT_EQUAL_UINT(length, result);
                TEST_ASSERT_EQUAL_STRING(expected, buffer);
                for (index = length + 1; index < capacity; ++index) {
                    TEST_ASSERT_EQUAL_HEX8(0x5a, (uint8_t)buffer[index]);
                }
                TEST_ASSERT_EACH_EQUAL_HEX8(0x5a, area, 4);
                TEST_ASSERT_EACH_EQUAL_HEX8(0x5a, buffer + capacity, sizeof(area) - 4 - capacity);
            }
        }
    }
}

static void test_SWR031_invalid_arguments_and_emit(void)
{
    char line[VALIDATION_LOG_CAPACITY];
    TEST_ASSERT_EQUAL_UINT(0, validation_log_format(line, sizeof(line), standard, 5));
    TEST_ASSERT_EQUAL_UINT(0, validation_log_format(line, sizeof(line), standard, 255));
    TEST_ASSERT_EQUAL_UINT(0, validation_log_format(NULL, sizeof(line), standard, 0));
    TEST_ASSERT_EQUAL_UINT(0, validation_log_format(line, sizeof(line), NULL, 0));
    TEST_ASSERT_FALSE(validation_log_emit(standard, 5));
    TEST_ASSERT_FALSE(validation_log_emit(NULL, 0));
    TEST_ASSERT_EQUAL_UINT(0, uart_writes);
    TEST_ASSERT_TRUE(validation_log_emit(standard, SENSOR_DOUBLE_EVENT));
    TEST_ASSERT_EQUAL_UINT(1, uart_writes);
    TEST_ASSERT_EQUAL_STRING("LOG:TX:123456782C:EVENT=DOUBLE_PRESS\n", uart_text);
    uart_ok = false;
    TEST_ASSERT_FALSE(validation_log_emit(standard, SENSOR_LONG_EVENT));
    TEST_ASSERT_EQUAL_UINT(2, uart_writes);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR031_all_causes_exact_text_and_sensor_mapping);
    RUN_TEST(test_SWR031_every_byte_value_is_two_uppercase_digits);
    RUN_TEST(test_SWR031_boundary_values);
    RUN_TEST(test_SWR031_exact_capacity_boundary_and_no_overrun);
    RUN_TEST(test_SWR031_invalid_arguments_and_emit);
    return UNITY_END();
}
