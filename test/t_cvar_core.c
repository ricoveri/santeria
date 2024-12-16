/*
 * t_cvar_core.c
 * ---------------
 * Example test file
 */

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
    apConfigVariableInt i = 1;
    apConfigVariableFloat f = 1.0f;
    char s[] = "hello";
    apBool b = true;

    // test setting variables without registering them
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_NOT_FOUND, ap_cvar_setInt("test_int", i));
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_NOT_FOUND, ap_cvar_setFloat("test_float", f));
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_NOT_FOUND,
                      ap_cvar_setString("test_string", s));
    TEST_ASSERT_EQUAL(AP_ERR_CVAR_NOT_FOUND, ap_cvar_setBool("test_bool", b));

    // register the variables
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_register(&(apConfigVariableRegisterParams){
                                 .name = "test_int",
                                 .type = AP_CVAR_INT,
                                 .value = &i,
                                 .flags = 0,
                             }));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_register(&(apConfigVariableRegisterParams){
                                 .name = "test_float",
                                 .type = AP_CVAR_FLOAT,
                                 .value = &f,
                                 .flags = 0,
                             }));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_register(&(apConfigVariableRegisterParams){
                                 .name = "test_string",
                                 .type = AP_CVAR_STRING,
                                 .value = s,
                                 .flags = 0,
                             }));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_register(&(apConfigVariableRegisterParams){
                                 .name = "test_bool",
                                 .type = AP_CVAR_BOOL,
                                 .value = &b,
                                 .flags = 0,
                             }));

    // test setting variables after registering them
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_setInt("test_int", i));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_setFloat("test_float", f));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_setString("test_string", s));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_setBool("test_bool", b));

    apConfigVariableInt i2;
    apConfigVariableFloat f2;
    char s2[32];
    apBool b2;

    // test getting variables before setting them
    // CONTINUEHERE:these are faulty, debug them today
    // ---------------------
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_getInt("test_int", &i2));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_getFloat("test_float", &f2));
    // ---------------------
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_getString("test_string", s2));
    TEST_ASSERT_EQUAL(AP_OK, ap_cvar_getBool("test_bool", &b2));

    TEST_ASSERT_EQUAL(i, i2);
    TEST_ASSERT_EQUAL_FLOAT(f, f2);
    TEST_ASSERT_EQUAL_STRING(s, s2);
    TEST_ASSERT_EQUAL(b, b2);
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cvar_core);
    return UNITY_END();
}
