/*
 * t_cvar_args.c
 * ---------------
 * Test for configuration variables (argument parsing)
 */

#include "aperture/cvar/cvar_args.h"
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
void test_cvar_args(void) {
    // test ap_cvar_parseArgs
    apConfigOptions options = {0};
    char *argv[] = {"test_cvar_args", "-h", "-c", "config.txt"};
    int argc = 4;

    // test all flags
    TEST_ASSERT_EQUAL_INT(AP_OK, ap_cvar_parseArgs(argc, argv, &options));
    TEST_ASSERT_EQUAL_STRING("config.txt", options.config_file);
    TEST_ASSERT_EQUAL_INT(true, options.help);

    // test no flags
    char *argv2[] = {"test_cvar_args"};
    int argc2 = 1;
    TEST_ASSERT_EQUAL_INT(AP_OK, ap_cvar_parseArgs(argc2, argv2, &options));
    TEST_ASSERT_EQUAL(false, options.help);
    TEST_ASSERT_EQUAL(NULL, options.config_file);

    // test invalid flag
    char *argv3[] = {"test_cvar_args", "-x"};
    int argc3 = 2;
    TEST_ASSERT_EQUAL_INT(AP_ERR_CVAR_PARSE_ARGS,
                          ap_cvar_parseArgs(argc3, argv3, &options));
    TEST_ASSERT_EQUAL(false, options.help);
    TEST_ASSERT_EQUAL(NULL, options.config_file);

    // test only --help flag
    char *argv4[] = {"test_cvar_args", "-h"};
    int argc4 = 2;
    TEST_ASSERT_EQUAL_INT(AP_OK, ap_cvar_parseArgs(argc4, argv4, &options));
    TEST_ASSERT_EQUAL(true, options.help);
    TEST_ASSERT_EQUAL(NULL, options.config_file);

    // test only --config flag
    char *argv5[] = {"test_cvar_args", "-c", "config.txt"};
    int argc5 = 3;
    TEST_ASSERT_EQUAL_INT(AP_OK, ap_cvar_parseArgs(argc5, argv5, &options));
    TEST_ASSERT_EQUAL(false, options.help);
    TEST_ASSERT_EQUAL("config.txt", options.config_file);
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cvar_args);
    return UNITY_END();
}
