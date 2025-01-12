/*
 * t_hashmap.c
 * ---------------
 * Test file for hashmap
 */

#include "santeria/collection/cl_hashmap.h"
#include "santeria/memory/memory.h"
#include "test.h"

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

#define HMAP_SIZE 10
snMemoryAllocator *g_malloc;
snHashMap *g_hmap;

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
    sn_mem_allocatorNew(&g_malloc, SN_MALLOC_TYPE_STDC);
    sn_cl_hmapNew(&g_hmap, HMAP_SIZE, g_malloc);
}

// ---------------------------------------------------------
void tearDown(void) {
    // This is run after EACH test
    sn_cl_hmapDestroy(g_hmap);
    sn_mem_allocatorDestroy(g_malloc);
}

// ---------------------------------------------------------
void test_cl_hashmap(void) {
    // test sn_cl_hmapNew and sn_cl_hmapGetSize
    TEST_ASSERT_EQUAL(HMAP_SIZE, sn_cl_hmapGetSize(g_hmap));

    // test ap_cl_hmapInsert
    int value = 42;
    sn_cl_hmapUpsert(g_hmap, "key", &value);
    int *result;
    sn_cl_hmapGet(g_hmap, "key", (void **)&result);
    TEST_ASSERT_EQUAL(42, *result);

    // test sn_cl_hmapRemove
    int res;
    sn_cl_hmapRemove(g_hmap, "key");
    snError err = sn_cl_hmapGet(g_hmap, "key", (void *)&res);
    TEST_ASSERT_EQUAL(SN_ERR_CL_HMAP_GET, err);
}

// ---------------------------------------------------------
void test_cl_hashmap_iterations(void) {
    // test iterations over the hashmap

    int value = 42;
    sn_cl_hmapUpsert(g_hmap, "key1", &value);
    sn_cl_hmapUpsert(g_hmap, "key2", &value);
    sn_cl_hmapUpsert(g_hmap, "key3", &value);
    sn_cl_hmapUpsert(g_hmap, "key4", &value);
    sn_cl_hmapUpsert(g_hmap, "key5", &value);

    // NOLINTNEXTLINE(readability-identifier-length)
    int i = 0;
    for (snHashMapIterator *iter = sn_cl_hmapIterBegin(g_hmap);
         !sn_cl_hmapIterEnd(iter); sn_cl_hmapIterNext(iter)) {
        int *result = sn_cl_hmapIterGet(iter);
        TEST_ASSERT_EQUAL(42, *result);
        i++;
    }

    // test the number of iterations
    TEST_ASSERT_EQUAL(5, i);
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cl_hashmap);
    RUN_TEST(test_cl_hashmap_iterations);
    return UNITY_END();
}
