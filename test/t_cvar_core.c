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

static apMemoryAllocator *g_cvar_malloc = NULL;  // memory allocator

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
    ap_mem_allocNew(&g_cvar_malloc, AP_MALLOC_STDC);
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
    ap_mem_allocDestroy(g_cvar_malloc);
}

// ---------------------------------------------------------
void test_cvar_core(void) {
    // NOLINTBEGIN(readability-identifier-length)
    apConfigVariableInt i = 1;
    apConfigVariableFloat f = 1.0F;
    apBool b = true;

    apConfigVariableInt i2;
    apConfigVariableFloat f2;
    apBool b2;

    // test setting variables without registering them
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_NOT_FOUND, ap_cvar_setInt("test_int", i));
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_NOT_FOUND, ap_cvar_setFloat("test_float", f));
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_NOT_FOUND, ap_cvar_setBool("test_bool", b));

    // register the variables
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_register(&(apConfigVariableRegisterParams){
                                 .name = "test_int",
                                 .info = "test_int",
                                 .type = AP_CVAR_INT,
                                 .value = &i,
                                 .flags = 0,
                             }));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_register(&(apConfigVariableRegisterParams){
                                 .name = "test_float",
                                 .info = "test_float",
                                 .type = AP_CVAR_FLOAT,
                                 .value = &f,
                                 .flags = 0,
                             }));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_register(&(apConfigVariableRegisterParams){
                                 .name = "test_bool",
                                 .info = "test_bool",
                                 .type = AP_CVAR_BOOL,
                                 .value = &b,
                                 .flags = 0,
                             }));

    // test setting variables after registering them
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_setInt("test_int", i));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_setFloat("test_float", f));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_setBool("test_bool", b));

    // test getting variables after setting them
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_getInt("test_int", &i2));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_getFloat("test_float", &f2));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_getBool("test_bool", &b2));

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
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_NOT_FOUND,
                      ap_cvar_setString("test_string", s));

    // register the variables
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_register(&(apConfigVariableRegisterParams){
                                 .name = "test_string",
                                 .info = "test_string",
                                 .type = AP_CVAR_STRING,
                                 .value = "ap_cvar_register",
                                 .flags = 0,
                             }));

    // test setting variables after registering them
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_setString("test_string", s));

    // test getting variables after setting them
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_getString("test_string", s2));

    TEST_ASSERT_EQUAL_STRING(s, s2);

    // what if I try to set a string longer than AP_CVAR_MAX_STR_SIZE?
    char s3[AP_CVAR_MAX_STR_SIZE + 1];
    memset(s3, 'a', AP_CVAR_MAX_STR_SIZE);
    s3[AP_CVAR_MAX_STR_SIZE] = '\0';
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_INTEGRITY,
                      ap_cvar_setString("test_string", s3));

    // NOLINTEND(readability-identifier-length)
}

// ---------------------------------------------------------
void test_cvar_readonly(void) {
    // NOLINTBEGIN(readability-identifier-length)
    apConfigVariableInt i = 1;
    apConfigVariableInt i2 = 2;

    // register the variable
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_register(&(apConfigVariableRegisterParams){
                                 .name = "test_readonly",
                                 .info = "test_readonly",
                                 .type = AP_CVAR_INT,
                                 .value = &i,
                                 .flags = AP_CVAR_READONLY,
                             }));

    // test setting a read-only variable
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_INTEGRITY,
                      ap_cvar_setInt("test_readonly", i2));

    // NOLINTEND(readability-identifier-length)
}

// ---------------------------------------------------------
void test_cvar_incompatible_type(void) {
    // NOLINTBEGIN(readability-identifier-length)
    apConfigVariableInt i = 1;
    apConfigVariableFloat f = 1.0F;

    // register the variable
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_register(&(apConfigVariableRegisterParams){
                                 .name = "test_incompatible",
                                 .info = "test_incompatible",
                                 .type = AP_CVAR_INT,
                                 .value = &i,
                                 .flags = 0,
                             }));

    // test setting a variable with an incompatible type
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_INTEGRITY,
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
