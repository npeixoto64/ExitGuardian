#include "unity.h"
#include "app/validation_service.h"
#include "platform/uart.h"
#include <string.h>

static Validation state;
static UartReceive pending;
static uint8_t incoming;
static char output[64];
static unsigned int transmissions;
static bool write_ok;

void setUp(void)
{
    validation_init(&state);
    pending = UART_IDLE;
    incoming = 0;
    output[0] = '\0';
    transmissions = 0;
    write_ok = true;
}

void tearDown(void) {}

UartReceive platform_uart_receive(uint8_t *byte)
{
    UartReceive result = pending;
    *byte = incoming;
    pending = UART_IDLE;
    return result;
}

bool platform_uart_write(const char *text)
{
    ++transmissions;
    TEST_ASSERT_LESS_THAN(sizeof(output), strlen(text));
    strcpy(output, text);
    return write_ok;
}

static bool deliver(const char *text)
{
    bool result = true;
    while (*text != '\0' && result) {
        incoming = (uint8_t)*text++;
        pending = UART_BYTE;
        result = validation_service_poll(&state);
    }
    return result;
}

static void test_SWR011_idle_and_fresh_request(void)
{
    TEST_ASSERT_TRUE(validation_service_poll(&state));
    TEST_ASSERT_EQUAL_UINT(0, transmissions);
    TEST_ASSERT_TRUE(deliver("RUN:SVT-001"));
    TEST_ASSERT_EQUAL_UINT(0, transmissions);
    TEST_ASSERT_TRUE(deliver("\n"));
    TEST_ASSERT_EQUAL_UINT(1, transmissions);
    TEST_ASSERT_EQUAL_STRING("TEST:SVT-001:PASS\n", output);
    TEST_ASSERT_TRUE(deliver("RUN:SVT-001\r\n"));
    TEST_ASSERT_EQUAL_UINT(2, transmissions);
}

static void test_SWR011_receive_error_discards_line(void)
{
    TEST_ASSERT_TRUE(deliver("RUN:SVT-"));
    pending = UART_ERROR;
    incoming = '0';
    TEST_ASSERT_TRUE(validation_service_poll(&state));
    TEST_ASSERT_TRUE(deliver("01\n"));
    TEST_ASSERT_TRUE(deliver("RUN:SVT-002\n"));
    TEST_ASSERT_EQUAL_UINT(0, transmissions);
    TEST_ASSERT_TRUE(deliver("RUN:SVT-001\n"));
    TEST_ASSERT_EQUAL_UINT(1, transmissions);
}

static void test_SWR011_transmit_failure_propagates(void)
{
    write_ok = false;
    TEST_ASSERT_FALSE(deliver("RUN:SVT-001\n"));
    TEST_ASSERT_EQUAL_UINT(1, transmissions);
    TEST_ASSERT_TRUE(validation_service_poll(&state));
    TEST_ASSERT_EQUAL_UINT(1, transmissions);
}

static void test_SWR016_errored_line_feed_does_not_end_discard(void)
{
    TEST_ASSERT_TRUE(deliver("RUN:SVT-001"));
    TEST_ASSERT_TRUE(validation_service_poll(&state));
    pending = UART_ERROR;
    incoming = '\n';
    TEST_ASSERT_TRUE(validation_service_poll(&state));
    TEST_ASSERT_TRUE(deliver("RUN:SVT-001\n"));
    TEST_ASSERT_EQUAL_UINT(0, transmissions);
    TEST_ASSERT_TRUE(deliver("RUN:SVT-001\n"));
    TEST_ASSERT_EQUAL_UINT(1, transmissions);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR011_idle_and_fresh_request);
    RUN_TEST(test_SWR011_receive_error_discards_line);
    RUN_TEST(test_SWR011_transmit_failure_propagates);
    RUN_TEST(test_SWR016_errored_line_feed_does_not_end_discard);
    return UNITY_END();
}