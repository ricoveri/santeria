/*
 * t_hello.c
 * ---------------
 * Example test file
 */
// CONTINUEHERE

#include "aperture/memory/memory.h"
#include "test.h"

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

static apMemoryAllocator *null_malloc = NULL;
static apMemoryAllocator *stdc_malloc = NULL;

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
    ap_mem_allocNew(&null_malloc, AP_MALLOC_NULL);
    ap_mem_allocNew(&stdc_malloc, AP_MALLOC_STDC);
}

// ---------------------------------------------------------
void tearDown(void) {
    // This is run after EACH test
    ap_mem_allocDestroy(null_malloc);
    ap_mem_allocDestroy(stdc_malloc);
}

// ---------------------------------------------------------
void test_malloc_null(void) {
    // should always return AP_ERR_MEM_NULL and set ptr to NULL
    void *ptr = NULL;
    TEST_ASSERT(ap_mem_malloc(null_malloc, &ptr, 0) == AP_ERR_MEM_NULL);
    TEST_ASSERT(ptr == NULL);
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_malloc_null);
    return UNITY_END();
}
