/*
 * t_hello.c
 * ---------------
 * Example test file
 */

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
void test_Hello(void) {
    int hello = 1;
    TEST_ASSERT(hello == 1);  // this one will pass
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_Hello);
    return UNITY_END();
}
