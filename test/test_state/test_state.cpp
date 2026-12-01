#include "system/StateManager.h"

#include <cstring>

#if defined(PIO_UNIT_TESTING) || __has_include(<unity.h>)
#include <unity.h>
#else
#include <cstdio>
#include <cstdlib>
#define TEST_ASSERT_TRUE(cond) do { if (!(cond)) { std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); std::exit(1); } } while (0)
#define TEST_ASSERT_FALSE(cond) TEST_ASSERT_TRUE(!(cond))
#define TEST_ASSERT_EQUAL_INT(exp, act) do { if ((exp) != (act)) { std::fprintf(stderr, "FAIL %s:%d: expected %d got %d\n", __FILE__, __LINE__, static_cast<int>(exp), static_cast<int>(act)); std::exit(1); } } while (0)
#define TEST_ASSERT_EQUAL_UINT32(exp, act) do { if ((exp) != (act)) { std::fprintf(stderr, "FAIL %s:%d: expected %u got %u\n", __FILE__, __LINE__, static_cast<unsigned>(exp), static_cast<unsigned>(act)); std::exit(1); } } while (0)
#define TEST_ASSERT_EQUAL_STRING(exp, act) do { if (std::strcmp((exp), (act)) != 0) { std::fprintf(stderr, "FAIL %s:%d: expected '%s' got '%s'\n", __FILE__, __LINE__, (exp), (act)); std::exit(1); } } while (0)
#define UNITY_BEGIN() ((void)0)
#define UNITY_END() 0
#define RUN_TEST(fn) do { fn(); std::printf("PASS %s\n", #fn); } while (0)
void setUp(void);
void tearDown(void);
#endif

void setUp(void) {}
void tearDown(void) {}

void test_initial_state_is_disconnected(void) {
    StateManager sm;
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ControllerState::DISCONNECTED), static_cast<int>(sm.getState()));
    TEST_ASSERT_FALSE(sm.isConnected());
    TEST_ASSERT_EQUAL_UINT32(0, sm.getConsecutiveFailures());
    TEST_ASSERT_EQUAL_STRING("", sm.getLastError());
}

void test_happy_path_transitions(void) {
    StateManager sm;

    TEST_ASSERT_TRUE(sm.startScan(100));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ControllerState::SCANNING), static_cast<int>(sm.getState()));

    TEST_ASSERT_TRUE(sm.onDeviceFound(250));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ControllerState::CONNECTING), static_cast<int>(sm.getState()));

    TEST_ASSERT_TRUE(sm.onConnected(600));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ControllerState::CONNECTED), static_cast<int>(sm.getState()));
    TEST_ASSERT_TRUE(sm.isConnected());
    TEST_ASSERT_EQUAL_UINT32(600, sm.getStateEnteredAtMs());
}

void test_invalid_transitions_are_rejected(void) {
    StateManager sm;

    TEST_ASSERT_FALSE(sm.onDeviceFound(10));
    TEST_ASSERT_FALSE(sm.onConnected(20));
    TEST_ASSERT_FALSE(sm.onScanFinishedNoTarget(30));
    TEST_ASSERT_FALSE(sm.onUnexpectedDisconnect("not connected", 40));

    TEST_ASSERT_TRUE(sm.startScan(50));
    TEST_ASSERT_FALSE(sm.startScan(60));
    TEST_ASSERT_FALSE(sm.onConnected(70));
}

void test_connection_failure_and_recovery(void) {
    StateManager sm;

    TEST_ASSERT_TRUE(sm.startScan(100));
    TEST_ASSERT_TRUE(sm.onDeviceFound(200));
    TEST_ASSERT_TRUE(sm.onConnectionFailed("BLE connect timeout", 500));

    TEST_ASSERT_EQUAL_INT(static_cast<int>(ControllerState::ERROR), static_cast<int>(sm.getState()));
    TEST_ASSERT_EQUAL_UINT32(1, sm.getConsecutiveFailures());
    TEST_ASSERT_EQUAL_STRING("BLE connect timeout", sm.getLastError());

    TEST_ASSERT_FALSE(sm.shouldAttemptReconnect(4000, 5000, 8000));
    TEST_ASSERT_TRUE(sm.shouldAttemptReconnect(8500, 5000, 8000));

    TEST_ASSERT_TRUE(sm.recoverFromError(8500));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ControllerState::DISCONNECTED), static_cast<int>(sm.getState()));
}

void test_unexpected_disconnect_and_reconnect_schedule(void) {
    StateManager sm;

    sm.startScan(100);
    sm.onDeviceFound(200);
    sm.onConnected(300);

    TEST_ASSERT_TRUE(sm.onUnexpectedDisconnect("BLE link dropped", 1000));
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ControllerState::DISCONNECTED), static_cast<int>(sm.getState()));
    TEST_ASSERT_EQUAL_STRING("BLE link dropped", sm.getLastError());

    TEST_ASSERT_FALSE(sm.shouldAttemptReconnect(5999, 5000, 8000));
    TEST_ASSERT_TRUE(sm.shouldAttemptReconnect(6000, 5000, 8000));
}

void test_reset_clears_failures_and_errors(void) {
    StateManager sm;
    sm.setError("Radio fault", 123);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ControllerState::ERROR), static_cast<int>(sm.getState()));
    TEST_ASSERT_EQUAL_UINT32(1, sm.getConsecutiveFailures());

    sm.reset(500);
    TEST_ASSERT_EQUAL_INT(static_cast<int>(ControllerState::DISCONNECTED), static_cast<int>(sm.getState()));
    TEST_ASSERT_EQUAL_UINT32(0, sm.getConsecutiveFailures());
    TEST_ASSERT_EQUAL_STRING("", sm.getLastError());
    TEST_ASSERT_EQUAL_UINT32(500, sm.getStateEnteredAtMs());
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_initial_state_is_disconnected);
    RUN_TEST(test_happy_path_transitions);
    RUN_TEST(test_invalid_transitions_are_rejected);
    RUN_TEST(test_connection_failure_and_recovery);
    RUN_TEST(test_unexpected_disconnect_and_reconnect_schedule);
    RUN_TEST(test_reset_clears_failures_and_errors);
    return UNITY_END();
}
