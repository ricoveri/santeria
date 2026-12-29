/*
 * t_fe_main.c
 * ---------------
 * Frontend test cases
 */

#include "santeria/error.h"
#include "santeria/frontend.h"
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
    TEST_ASSERT_EQUAL(SN_ERR_FE_INVALID_ARGV, sn_fe_main(0, NULL));

    // the main loop only ends on a quit event or sn_fe_break(): request the
    // break before every call that reaches the loop, or it would run forever
    sn_fe_break();
    TEST_ASSERT_EQUAL(SN_OK, sn_fe_main(1, (char *[]){"aperture"}));

    // call main with valid config
    char *argv[] = {"aperture", "-c", "test/files/config_ideal.toml"};
    sn_fe_break();
    TEST_ASSERT_EQUAL(SN_OK, sn_fe_main(3, argv));

    // call main with valid config
    // it should still return SN_OK since it will ignore the invalid config
    char *argv2[] = {"aperture", "-c", "test/files/config_invalid.toml"};
    sn_fe_break();
    TEST_ASSERT_EQUAL(SN_OK, sn_fe_main(3, argv));

    // call main with random arguments (should ignore them and return SN_OK)
    char *argv3[] = {"aperture", "-r"};
    TEST_ASSERT_EQUAL(SN_ERR_CVAR_HELP_REQUESTED, sn_fe_main(2, argv));

    // call main with help flag
    char *argv4[] = {"aperture", "-h"};
    TEST_ASSERT_EQUAL(SN_ERR_CVAR_HELP_REQUESTED, sn_fe_main(2, argv));
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_fe_main);
    return UNITY_END();
}
