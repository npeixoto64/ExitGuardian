#include "unity.h"
#include "app/validation.h"

static Validation state;

void setUp(void) { validation_init(&state); }
void tearDown(void) {}

static const char *feed_line(const char *line)
{
    const char *result = NULL;
    while (*line != '\0') {
        result = validation_feed(&state, (uint8_t)*line++);
        if (*line != '\0') {
            TEST_ASSERT_NULL(result);
        }
    }
    return result;
}

static void test_SWR011_complete_and_fragmented_requests(void)
{
    TEST_ASSERT_TRUE(validation_smoke_test());
    TEST_ASSERT_EQUAL_STRING("TEST:SVT-001:PASS\n", feed_line("RUN:SVT-001\n"));
    TEST_ASSERT_NULL(feed_line("RUN:SVT-"));
    TEST_ASSERT_NULL(feed_line("001\r"));
    TEST_ASSERT_EQUAL_STRING("TEST:SVT-001:PASS\n", feed_line("\n"));
    TEST_ASSERT_EQUAL_STRING("TEST:SVT-001:PASS\n", feed_line("RUN:SVT-001\n"));
}

static void test_SWR011_rejects_malformed_records(void)
{
    const char *invalid[] = {"\n", "RUN:SVT-002\n", "RUN:SVT-001X\n",
        "X RUN:SVT-001\n", "RUN:SVT-001\r\r\n", "RUN:SVT-\r001\n",
        "run:SVT-001\n", "RUN:SVT-001\rX\n"};
    unsigned int index;
    for (index = 0; index < sizeof(invalid) / sizeof(invalid[0]); ++index) {
        TEST_ASSERT_NULL(feed_line(invalid[index]));
        TEST_ASSERT_EQUAL_STRING("TEST:SVT-001:PASS\n", feed_line("RUN:SVT-001\n"));
    }
    TEST_ASSERT_NULL(feed_line("RUN:SVT-001"));
    TEST_ASSERT_NULL(validation_feed(&state, 0));
    TEST_ASSERT_NULL(feed_line("\n"));
    TEST_ASSERT_NULL(validation_feed(&state, 0xff));
    TEST_ASSERT_NULL(feed_line("RUN:SVT-001\n"));
}

static void test_SWR011_bounded_discard_and_receive_error(void)
{
    unsigned int index;
    TEST_ASSERT_NULL(feed_line("RUN:SVT-001"));
    for (index = 0; index < 1024; ++index) {
        TEST_ASSERT_NULL(validation_feed(&state, 'X'));
        TEST_ASSERT_LESS_OR_EQUAL_UINT8(sizeof("RUN:SVT-001") - 1, state.matched);
    }
    TEST_ASSERT_NULL(feed_line("RUN:SVT-001\n"));
    TEST_ASSERT_EQUAL_STRING("TEST:SVT-001:PASS\n", feed_line("RUN:SVT-001\n"));
    TEST_ASSERT_NULL(feed_line("RUN:SVT-"));
    validation_invalidate(&state);
    TEST_ASSERT_NULL(feed_line("001\n"));
    TEST_ASSERT_EQUAL_STRING("TEST:SVT-001:PASS\n", feed_line("RUN:SVT-001\n"));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_SWR011_complete_and_fragmented_requests);
    RUN_TEST(test_SWR011_rejects_malformed_records);
    RUN_TEST(test_SWR011_bounded_discard_and_receive_error);
    return UNITY_END();
}