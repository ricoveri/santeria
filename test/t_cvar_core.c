/*
 * t_cvar_core.c
 * ---------------
 * Example test file
 */

#include <string.h>

#include "aperture/cvar/cvar_core.h"
#include "aperture/memory/memory.h"
#include "test.h"

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

static snMemoryAllocator *g_cvar_malloc = NULL;  // memory allocator

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
    sn_mem_allocatorNew(&g_cvar_malloc, SN_MALLOC_TYPE_STDC);
    apConfigInitParams params = {
        .mem_allocator = g_cvar_malloc,
        .parse_cmd_line = false,
        .setup_defaults = false,
        .argv = NULL,
        .argc = 0,
    };
    ap_cvar_init(&params);
}

// ---------------------------------------------------------
void tearDown(void) {
    // This is run after EACH test
    ap_cvar_shutDown();
    sn_mem_allocatorDestroy(g_cvar_malloc);
}

// ---------------------------------------------------------
void test_cvar_core(void) {
    // NOLINTBEGIN(readability-identifier-length)
    apConfigVariableInt i = 1;
    apConfigVariableFloat f = 1.0F;
    snBool b = true;

    apConfigVariableInt i2;
    apConfigVariableFloat f2;
    snBool b2;

    // test setting variables without registering them
    TEST_ASSERT_EQUAL(SN_ERR_CVAR_NOT_FOUND, ap_cvar_setInt("test_int", i));
    TEST_ASSERT_EQUAL(SN_ERR_CVAR_NOT_FOUND, ap_cvar_setFloat("test_float", f));
    TEST_ASSERT_EQUAL(SN_ERR_CVAR_NOT_FOUND, ap_cvar_setBool("test_bool", b));

    // register the variables
    TEST_ASSERT_EQUAL(SN_OK,
                      AP_CVAR_REG_INT("test_int", "test_int", i, AP_CVAR_NONE));
    TEST_ASSERT_EQUAL(
        SN_OK, AP_CVAR_REG_FLT("test_float", "test_float", f, AP_CVAR_NONE));
    TEST_ASSERT_EQUAL(
        SN_OK, AP_CVAR_REG_BOOL("test_bool", "test_bool", b, AP_CVAR_NONE));

    // test setting variables after registering them
    TEST_ASSERT_EQUAL(SN_OK, ap_cvar_setInt("test_int", i));
    TEST_ASSERT_EQUAL(SN_OK, ap_cvar_setFloat("test_float", f));
    TEST_ASSERT_EQUAL(SN_OK, ap_cvar_setBool("test_bool", b));

    // test getting variables after setting them
    TEST_ASSERT_EQUAL(SN_OK, ap_cvar_getInt("test_int", &i2));
    TEST_ASSERT_EQUAL(SN_OK, ap_cvar_getFloat("test_float", &f2));
    TEST_ASSERT_EQUAL(SN_OK, ap_cvar_getBool("test_bool", &b2));

    TEST_ASSERT_EQUAL(i, i2);
    TEST_ASSERT_EQUAL_FLOAT(f, f2);
    TEST_ASSERT_EQUAL(b, b2);
    // NOLINTEND(readability-identifier-length)
}

// ---------------------------------------------------------
void test_cvar_string(void) {
    // NOLINTBEGIN(readability-identifier-length)
    char s[] = "hello";
    apConfigVariableString s2;

    // test setting variables without registering them
    TEST_ASSERT_EQUAL(SN_ERR_CVAR_NOT_FOUND,
                      ap_cvar_setString("test_string", s));

    // register the variables
    TEST_ASSERT_EQUAL(SN_OK, AP_CVAR_REG_STR("test_string", "test_string",
                                             "ap_cvar_register", AP_CVAR_NONE));

    // test setting variables after registering them
    TEST_ASSERT_EQUAL(SN_OK, ap_cvar_setString("test_string", s));

    // test getting variables after setting them
    TEST_ASSERT_EQUAL(SN_OK, ap_cvar_getString("test_string", s2));

    TEST_ASSERT_EQUAL_STRING(s, s2);

    // what if I try to set a string longer than SN_CVAR_MAX_STR_SIZE?
    char s3[SN_CVAR_MAX_STR_SIZE + 1];
    memset(s3, 'a', SN_CVAR_MAX_STR_SIZE);
    s3[SN_CVAR_MAX_STR_SIZE] = '\0';
    TEST_ASSERT_EQUAL(SN_ERR_CVAR_INTEGRITY,
                      ap_cvar_setString("test_string", s3));

    // NOLINTEND(readability-identifier-length)
}

// ---------------------------------------------------------
void test_cvar_readonly(void) {
    // NOLINTBEGIN(readability-identifier-length)
    apConfigVariableInt i = 1;
    apConfigVariableInt i2 = 2;

    // register the variable
    TEST_ASSERT_EQUAL(SN_OK, AP_CVAR_REG_INT("test_readonly", "test_readonly",
                                             i, AP_CVAR_READONLY));

    // test setting a read-only variable
    TEST_ASSERT_EQUAL(SN_ERR_CVAR_INTEGRITY,
                      ap_cvar_setInt("test_readonly", i2));

    // NOLINTEND(readability-identifier-length)
}

// ---------------------------------------------------------
void test_cvar_incompatible_type(void) {
    // NOLINTBEGIN(readability-identifier-length)
    apConfigVariableInt i = 1;
    apConfigVariableFloat f = 1.0F;

    // register the variable
    TEST_ASSERT_EQUAL(
        SN_OK, AP_CVAR_REG_INT("test_incompatible", "test_incompatible", i, 0));

    // test setting a variable with an incompatible type
    TEST_ASSERT_EQUAL(SN_ERR_CVAR_INTEGRITY,
                      ap_cvar_setFloat("test_incompatible", f));

    // NOLINTEND(readability-identifier-length)
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cvar_core);
    RUN_TEST(test_cvar_string);
    RUN_TEST(test_cvar_readonly);
    RUN_TEST(test_cvar_incompatible_type);
    return UNITY_END();
}
