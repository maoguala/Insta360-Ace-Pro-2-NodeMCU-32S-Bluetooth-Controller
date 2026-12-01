#include "hardware/Button.h"

#if defined(PIO_UNIT_TESTING) || __has_include(<unity.h>)
#include <unity.h>
#else
#include <cstdio>
#include <cstdlib>
#define TEST_ASSERT_TRUE(cond) do { if (!(cond)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); std::exit(1); } } while (0)
#define TEST_ASSERT_FALSE(cond) TEST_ASSERT_TRUE(!(cond))
#define TEST_ASSERT_EQUAL_INT(exp, act) do { if ((exp) != (act)) { std::fprintf(stderr, "FAIL %s:%d: expected %d got %d\n", __FILE__, __LINE__, static_cast<int>(exp), static_cast<int>(act)); std::exit(1); } } while (0)
#define UNITY_BEGIN() ((void)0)
#define UNITY_END() 0
#define RUN_TEST(fn) do { fn(); std::printf("PASS %s\n", #fn); } while (0)
void setUp(void);
void tearDown(void);
#endif

void setUp(void) {}
void tearDown(void) {}

void test_idle_emits_no_events(void) {
    Button btn(25, true, 35, 800);
    btn.begin();

    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(0, true)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(50, true)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(1000, true)));
    TEST_ASSERT_FALSE(btn.isPressed());
    TEST_ASSERT_FALSE(btn.justPressed());
    TEST_ASSERT_FALSE(btn.justReleased());
}

void test_bounce_shorter_than_debounce_is_ignored(void) {
    Button btn(25, true, 35, 800);
    btn.begin();

    btn.update(0, true);
    // Bounce low for 20 ms then back high -> must not trigger PRESSED or SHORT_PRESS
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(10, false)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(30, false)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(31, true)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(100, true)));
    TEST_ASSERT_FALSE(btn.isPressed());
}

void test_short_press_and_release_detection(void) {
    Button btn(25, true, 35, 800);
    btn.begin();

    btn.update(0, true);
    btn.update(10, false);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(44, false)));

    // Debounce completes at t = 45 (10 + 35)
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::PRESSED), static_cast<int>(btn.update(45, false)));
    TEST_ASSERT_TRUE(btn.isPressed());
    TEST_ASSERT_TRUE(btn.justPressed());

    // Subsequent poll while held emits NONE (duplicate press prevention)
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(100, false)));
    TEST_ASSERT_FALSE(btn.justPressed());

    // Release at t = 200, debounces at t = 235 (held 190 ms < 800 ms)
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(200, true)));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::SHORT_PRESS), static_cast<int>(btn.update(235, true)));
    TEST_ASSERT_FALSE(btn.isPressed());
    TEST_ASSERT_TRUE(btn.justReleased());
    TEST_ASSERT_TRUE(btn.justShortPressed());
    TEST_ASSERT_FALSE(btn.justLongPressed());

    // Next tick clears flags and returns NONE
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(250, true)));
    TEST_ASSERT_FALSE(btn.justReleased());
    TEST_ASSERT_FALSE(btn.justShortPressed());
}

void test_long_press_and_no_duplicate_events(void) {
    Button btn(26, true, 35, 800);
    btn.begin();

    btn.update(0, true);
    btn.update(100, false);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::PRESSED), static_cast<int>(btn.update(135, false)));

    // Just before 800 ms threshold (135 + 799 = 934)
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(934, false)));

    // Threshold reached at 135 + 800 = 935
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::LONG_PRESS), static_cast<int>(btn.update(935, false)));
    TEST_ASSERT_TRUE(btn.justLongPressed());

    // Continuing to hold must not fire LONG_PRESS again
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::NONE), static_cast<int>(btn.update(1500, false)));
    TEST_ASSERT_FALSE(btn.justLongPressed());

    // Release after long press emits RELEASED (not SHORT_PRESS)
    btn.update(1600, true);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::RELEASED), static_cast<int>(btn.update(1635, true)));
    TEST_ASSERT_TRUE(btn.justReleased());
    TEST_ASSERT_FALSE(btn.justShortPressed());
    TEST_ASSERT_FALSE(btn.isPressed());
}

void test_millis_rollover_safety(void) {
    Button btn(27, true, 35, 800);
    btn.begin();

    btn.update(0xFFFFFFD0UL, true);
    btn.update(0xFFFFFFE0UL, false);
    // 0xFFFFFFE0 + 35 = 0x00000003 after uint32_t wraparound
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::PRESSED),
                          static_cast<int>(btn.update(0x00000003UL, false)));
    TEST_ASSERT_TRUE(btn.isPressed());
}

void test_active_high_configuration(void) {
    Button btn(25, false, 20, 500);
    btn.begin();

    btn.update(0, false);
    btn.update(10, true);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::PRESSED), static_cast<int>(btn.update(30, true)));
    btn.update(100, false);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ButtonEvent::SHORT_PRESS), static_cast<int>(btn.update(120, false)));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_idle_emits_no_events);
    RUN_TEST(test_bounce_shorter_than_debounce_is_ignored);
    RUN_TEST(test_short_press_and_release_detection);
    RUN_TEST(test_long_press_and_no_duplicate_events);
    RUN_TEST(test_millis_rollover_safety);
    RUN_TEST(test_active_high_configuration);
    return UNITY_END();
}
