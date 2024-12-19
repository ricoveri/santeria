/*
 * t_fe_main.c
 * ---------------
 * Frontend test cases
 */

#include "aperture/error.h"
#include "aperture/frontend.h"
#include "test.h"

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
}

// ---------------------------------------------------------
void tearDown(void) {
    // This is run after EACH test
}

// ---------------------------------------------------------
void test_fe_main(void) {
    // call the main entry point (with no arguments)
    TEST_ASSERT_EQUAL(AP_ERR_FE_INVALID_ARGV, ap_fe_main(0, NULL));

    // call main with valid config
    char *argv[] = {"aperture", "-c", "test/files/config_ideal.toml"};
    TEST_ASSERT_EQUAL(AP_OK, ap_fe_main(3, argv));

    // call main with valid config
    // it should still return AP_OK since it will ignore the invalid config
    char *argv2[] = {"aperture", "-c", "test/files/config_invalid.toml"};
    TEST_ASSERT_EQUAL(AP_OK, ap_fe_main(3, argv));

    // call main with random arguments (should ignore them and return AP_OK)
    char *argv3[] = {"aperture", "-c", "test/files/config_ideal.toml", "-r"};
    TEST_ASSERT_EQUAL(AP_OK, ap_fe_main(4, argv));
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_fe_main);
    return UNITY_END();
}
