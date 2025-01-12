/*
 * t_cvar_configfile.c
 * ---------------
 * Test for configuration file parsing
 */

#include "aperture/cvar/cvar_configfile.h"
#include "aperture/cvar/cvar_core.h"
#include "aperture/memory/memory.h"
#include "test.h"

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

snMemoryAllocator *g_malloc = NULL;  // memory allocator

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
    // set up memory allocator
    sn_mem_allocatorNew(&g_malloc, SN_MALLOC_TYPE_STDC);

    // init cvar system
    ap_cvar_init(&(snConfigInitParams){
        .mem_allocator = g_malloc,
        .argv = NULL,
        .argc = 0,
        .parse_cmd_line = false,
        .setup_defaults = false,
    });

    // register a couple cvars

    // int cvar
    SN_CVAR_REG_INT("test_int", "Test configuration variable 1", 0,
                    SN_CVAR_NONE);

    // boolean cvar
    SN_CVAR_REG_BOOL("test_bool", "Test configuration variable 2", false,
                     SN_CVAR_NONE);
}

// ---------------------------------------------------------
void tearDown(void) {
    // This is run after EACH test
    ap_cvar_shutDown();                 // shut down cvar system
    sn_mem_allocatorDestroy(g_malloc);  // delete memory allocator
}

// ---------------------------------------------------------
void test_cvar_setFromConfigFile(void) {
    snConfigVariableInt test_int;
    snBool test_bool;

    // test reading from files/config_ideal.toml
    // NOTE: changes in the file will break this test
    // NOTE: if you change files/config_ideal.toml, you must update this test
    // accordingly
    // and reconfigure the project in CMake to copy the new file to the build
    // dir
    TEST_ASSERT_EQUAL_INT(SN_OK,
                          sn_cvar_setFromConfigFile("files/config_ideal.toml"));
    ap_cvar_getInt("test_int", &test_int);
    ap_cvar_getBool("test_bool", &test_bool);
    TEST_ASSERT_EQUAL_INT(42, test_int);
    TEST_ASSERT_EQUAL_INT(true, test_bool);

    // test reading from inexistent file
    TEST_ASSERT_EQUAL_INT(SN_ERR_CVAR_CONFIG_FILE,
                          sn_cvar_setFromConfigFile("files/inexistent.toml"));

    // test reading from files/config_invalid.toml
    // which doesn't have the [config] table
    TEST_ASSERT_EQUAL_INT(
        SN_ERR_CVAR_CONFIG_FILE,
        sn_cvar_setFromConfigFile("files/config_invalid_table.toml"));

    // test reading from a file with an non-registered cvar
    // it should ignore the non-registered cvar and log a warning
    TEST_ASSERT_EQUAL_INT(
        SN_OK, sn_cvar_setFromConfigFile("files/config_non_registered.toml"));

    // test reading from a file with an invalid cvar type
    // it should ignore the invalid cvar and log a warning
    TEST_ASSERT_EQUAL_INT(
        SN_OK, sn_cvar_setFromConfigFile("files/config_invalid_cvar.toml"));

    // test reading from an invalid TOML file
    // it should err with SN_ERR_CVAR_CONFIG_FILE
    TEST_ASSERT_EQUAL_INT(
        SN_ERR_CVAR_CONFIG_FILE,
        sn_cvar_setFromConfigFile("files/config_invalid_toml.toml"));
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cvar_setFromConfigFile);
    return UNITY_END();
}
