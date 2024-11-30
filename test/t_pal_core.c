/*
 * t_pal_core.c
 * ---------------
 * Test for PAL core functions
 */

#include "aperture/error.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal.h"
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
    ap_pal_shutDown();
}

// ap_pal_init
// ---------------------------------------------------------
void test_init(void) {
    // ap_pal_init should return AP_OK if called before
    // ap_pal_init has been called
    if (ap_pal_init(NULL) == AP_OK) {
        // ap_pal_init should return AP_ERR_PAL_INIT if called after
        // ap_pal_init has been called
        TEST_ASSERT(ap_pal_init(NULL) == AP_ERR_PAL_INIT);
    }
}

// ap_pal_wasInit
// ---------------------------------------------------------
void test_wasInit(void) {
    ap_pal_init(NULL);  // initialize PAL

    // ap_pal_wasInit should return true after ap_pal_init has been called
    TEST_ASSERT(ap_pal_wasInit() == true);

    ap_pal_shutDown();  // shut down PAL

    // ap_pal_wasInit should return false after ap_pal_shutDown has been called
    TEST_ASSERT(ap_pal_wasInit() == false);
}

// ap_pal_shutDown
// ---------------------------------------------------------
void test_shutDown(void) {
    // ap_pal_shutDown should return AP_ERR_PAL_SHUTDOWN if called before
    // ap_pal_init has been called
    TEST_ASSERT(ap_pal_shutDown() == AP_ERR_PAL_SHUTDOWN);
}

// ---------------------------------------------------------
void test_pollEvents(void) {
    apPALEvent event;
    // ap_pal_pollEvents should return AP_ERR_PAL_POLL_EVENTS if called before
    // ap_pal_init has been called
    TEST_ASSERT(ap_pal_pollEvents(&event) == AP_ERR_PAL_POLL_EVENTS);
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_init);
    RUN_TEST(test_wasInit);
    RUN_TEST(test_shutDown);
    RUN_TEST(test_pollEvents);
    return UNITY_END();
}
