#include "app/sensor_app.h"
#include "app/validation_log.h"
#include "app/validation_service.h"
#include "fake_sensor.h"
#include "platform/uart.h"
#include "unity.h"
#include <stdio.h>
#include <string.h>

#define MAX_LINES 16
#define MAX_EVENTS 8
#define MAX_SCRIPT 64

typedef struct {
    uint32_t tick;
    bool reed;
    bool high;
} Contact;

typedef struct {
    uint32_t tick;
    UartReceive result;
    uint8_t byte;
} Receive;

static SensorApp app;
static Validation validation;
static uint8_t registers[47];
static uint8_t fifo[SENSOR_PACKET_SIZE];
static uint8_t sent[MAX_EVENTS][SENSOR_PACKET_SIZE];
static unsigned transmissions;
static unsigned attempts;
static uint8_t causes[MAX_EVENTS];
static char lines[MAX_LINES][VALIDATION_LOG_CAPACITY + 8];
static unsigned line_count;
static bool uart_ok;
static Contact contacts[MAX_SCRIPT];
static unsigned contact_count;
static Receive receives[MAX_SCRIPT * 2];
static unsigned receive_count;
static unsigned receive_next;
static bool stopped;

void setUp(void)
{
    fake_sensor_reset();
    memset(registers, 0, sizeof(registers));
    registers[41] = 0x59;
    registers[42] = 0x7f;
    registers[43] = 0x3f;
    memset(lines, 0, sizeof(lines));
    transmissions = 0;
    attempts = 0;
    line_count = 0;
    contact_count = 0;
    receive_count = 0;
    receive_next = 0;
    uart_ok = true;
    stopped = false;
    fake_sensor.battery_result = PLATFORM_DONE;
    fake_sensor.battery_sample = 1638;
    validation_init(&validation);
    sensor_app_init(&app, 0x12345678UL, 0);
}

void tearDown(void)
{
    TEST_ASSERT_FALSE(fake_sensor.trace_overflow);
}

bool platform_uart_write(const char *text)
{
    TEST_ASSERT_LESS_THAN(MAX_LINES, line_count);
    TEST_ASSERT_LESS_THAN(sizeof(lines[0]), strlen(text));
    strcpy(lines[line_count++], text);
    return uart_ok;
}

UartReceive platform_uart_receive(uint8_t *byte)
{
    if (receive_next < receive_count &&
        receives[receive_next].tick == fake_sensor.inputs.tick) {
        *byte = receives[receive_next].byte;
        return receives[receive_next++].result;
    }
    return UART_IDLE;
}

static void reply(void)
{
    memset(fake_sensor.spi_reply, 0, sizeof(fake_sensor.spi_reply));
    switch (fake_sensor.spi_transmit[0]) {
    case 0x40: memcpy(registers, fake_sensor.spi_transmit + 1, 41); break;
    case 0x6c: memcpy(registers + 44, fake_sensor.spi_transmit + 1, 3); break;
    case 0xc0: memcpy(fake_sensor.spi_reply + 1, registers, sizeof(registers)); break;
    case 0xbe: fake_sensor.spi_reply[1] = 0x50; break;
    case 0x7f: memcpy(fifo, fake_sensor.spi_transmit + 1, sizeof(fifo)); break;
    case 0x35:
        TEST_ASSERT_EQUAL_MEMORY(app.sensor.packet, fifo, sizeof(fifo));
        TEST_ASSERT_LESS_THAN(MAX_EVENTS, transmissions);
        memcpy(sent[transmissions++], fifo, sizeof(fifo));
        fake_sensor_gdo(true);
        fake_sensor_gdo(false);
        break;
    case 0xf5: fake_sensor.spi_reply[1] = 1; break;
    case 0x30:
    case 0x3e:
    case 0x3d:
    case 0xfa:
    case 0x39: break;
    default: TEST_FAIL_MESSAGE("Unexpected radio command"); break;
    }
    fake_sensor.spi_result = PLATFORM_DONE;
}

static void at(uint32_t tick, bool reed, bool high)
{
    TEST_ASSERT_LESS_THAN(MAX_SCRIPT, contact_count);
    contacts[contact_count].tick = tick;
    contacts[contact_count].reed = reed;
    contacts[contact_count++].high = high;
}

static void feed(uint32_t tick, const char *text, UartReceive kind)
{
    while (*text != '\0') {
        TEST_ASSERT_LESS_THAN(MAX_SCRIPT * 2, receive_count);
        receives[receive_count].tick = tick++;
        receives[receive_count].result = kind;
        receives[receive_count++].byte = (uint8_t)*text++;
    }
}

/* Same order as the Debug main loop: sensor step, optional diagnostic, smoke service. */
static void step(uint32_t tick)
{
    unsigned index;
    fake_sensor.trace_count = 0;
    fake_sensor.inputs.tick = tick;
    for (index = 0; index < contact_count; ++index) {
        if (contacts[index].tick == tick) {
            fake_sensor_contact(contacts[index].reed, contacts[index].high);
        }
    }
    if (stopped) {
        return;
    }
    if (fake_sensor.spi_active) {
        reply();
    }
    if (sensor_app_step(&app, false)) {
        TEST_ASSERT_LESS_THAN(MAX_EVENTS, attempts);
        causes[attempts++] = app.sensor.cause;
        if (!validation_log_emit(app.sensor.packet, app.sensor.cause)) {
            stopped = true;
            return;
        }
    }
    if (!validation_service_poll(&validation)) {
        stopped = true;
    }
}

static void run(uint32_t from, uint32_t to)
{
    uint32_t tick;
    for (tick = from; tick <= to; ++tick) {
        step(tick);
    }
}

static const char *cause_name(uint8_t cause)
{
    static const char *const names[] = {"REED_OPEN", "REED_CLOSED", "SINGLE_PRESS",
                                        "DOUBLE_PRESS", "LONG_PRESS"};
    return names[cause];
}

static void expect_log(unsigned line, const uint8_t *packet, uint8_t cause)
{
    char expected[VALIDATION_LOG_CAPACITY];
    (void)snprintf(expected, sizeof(expected), "LOG:TX:%02X%02X%02X%02X%02X:EVENT=%s\n",
                   packet[0], packet[1], packet[2], packet[3], packet[4], cause_name(cause));
    TEST_ASSERT_EQUAL_STRING(expected, lines[line]);
}

static unsigned count_prefix(const char *prefix)
{
    unsigned index;
    unsigned count = 0;
    for (index = 0; index < line_count; ++index) {
        if (strncmp(lines[index], prefix, strlen(prefix)) == 0) {
            ++count;
        }
    }
    return count;
}

static void test_SWR031_one_log_per_attempt_matches_radio_fifo_and_cause(void)
{
    unsigned event;
    static const uint8_t expected_causes[] = {SENSOR_REED_CLOSED_EVENT, SENSOR_SINGLE_EVENT,
                                              SENSOR_DOUBLE_EVENT, SENSOR_LONG_EVENT,
                                              SENSOR_REED_OPEN_EVENT};
    at(1100, true, false);
    at(1500, false, false);
    at(1600, false, true);
    at(2500, false, false);
    at(2600, false, true);
    at(2700, false, false);
    at(2800, false, true);
    at(3300, false, false);
    at(5600, false, true);
    at(6000, true, true);
    run(0, 7000);
    TEST_ASSERT_EQUAL_UINT(5, attempts);
    TEST_ASSERT_EQUAL_UINT(5, transmissions);
    TEST_ASSERT_EQUAL_UINT(5, line_count);
    TEST_ASSERT_EQUAL_UINT(0, count_prefix("TEST:"));
    for (event = 0; event < 5; ++event) {
        TEST_ASSERT_EQUAL_UINT8(expected_causes[event], causes[event]);
        expect_log(event, sent[event], expected_causes[event]);
    }
    TEST_ASSERT_EQUAL_MEMORY(sent[0], sent[1], SENSOR_PACKET_SIZE);
    TEST_ASSERT_NOT_EQUAL(0, strcmp(lines[0], lines[1]));
    TEST_ASSERT_NOT_EQUAL(sent[1][4], sent[2][4]);
    TEST_ASSERT_NOT_EQUAL(sent[2][4], sent[3][4]);
}

static void test_SWR006_SWR031_logs_never_become_test_results(void)
{
    at(1100, true, false);
    at(3000, true, true);
    feed(1110, "RUN:SVT-001\n", UART_BYTE);
    feed(3014, "RUN:SVT-001", UART_BYTE);
    receives[receive_count].tick = 3025;
    receives[receive_count].result = UART_ERROR;
    receives[receive_count++].byte = '0';
    feed(3026, "\n", UART_BYTE);
    feed(4000, "RUN:SVT-0", UART_BYTE);
    feed(4009, "RUN:SVT-001\n", UART_BYTE);
    feed(4100, "RUN:SVT-002\n", UART_BYTE);
    feed(4200, "RUN:SVT-001\r\n", UART_BYTE);
    feed(4300, "RUN:SVT-001\n", UART_BYTE);
    run(0, 5000);
    TEST_ASSERT_EQUAL_UINT(2, attempts);
    TEST_ASSERT_EQUAL_UINT(2, count_prefix("LOG:TX:"));
    TEST_ASSERT_EQUAL_UINT(3, count_prefix("TEST:SVT-001:PASS\n"));
    TEST_ASSERT_EQUAL_UINT(5, line_count);
    TEST_ASSERT_EQUAL_UINT(receive_count, receive_next);
    TEST_ASSERT_EQUAL_UINT(0, count_prefix("TEST:SVT-001:FAIL"));
    TEST_ASSERT_EQUAL_STRING("TEST:SVT-001:PASS\n", lines[1]);
}

static void test_SWR016_SWR031_uart_failure_stops_without_replay(void)
{
    at(1100, true, false);
    uart_ok = false;
    run(0, 3000);
    TEST_ASSERT_TRUE(stopped);
    TEST_ASSERT_EQUAL_UINT(1, attempts);
    TEST_ASSERT_EQUAL_UINT(1, line_count);
    TEST_ASSERT_EQUAL_UINT(1, count_prefix("LOG:TX:"));
}

static void test_SWR016_smoke_response_failure_still_propagates(void)
{
    uart_ok = false;
    feed(100, "RUN:SVT-001\n", UART_BYTE);
    run(0, 200);
    TEST_ASSERT_TRUE(stopped);
    TEST_ASSERT_EQUAL_UINT(0, attempts);
    TEST_ASSERT_EQUAL_UINT(1, count_prefix("TEST:SVT-001:PASS\n"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR031_one_log_per_attempt_matches_radio_fifo_and_cause);
    RUN_TEST(test_SWR006_SWR031_logs_never_become_test_results);
    RUN_TEST(test_SWR016_SWR031_uart_failure_stops_without_replay);
    RUN_TEST(test_SWR016_smoke_response_failure_still_propagates);
    return UNITY_END();
}
