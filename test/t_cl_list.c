/*
 * t_cl_list.c
 * ---------------
 * Test file for list collection
 */

#include "santeria/collection/cl_list.h"
#include "santeria/memory/memory.h"
#include "test.h"

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

snMemoryAllocator* g_malloc = NULL;

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
    snError err = sn_mem_allocatorNew(&g_malloc, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        TEST_FAIL_MESSAGE("Failed to create memory allocator");
    }
}

// ---------------------------------------------------------
void tearDown(void) {
    // This is run after EACH test
    sn_mem_allocatorDestroy(g_malloc);
}

// ---------------------------------------------------------
void test_cl_list(void) {
    snList* list = NULL;
    snError err = sn_cl_listNew(&list, g_malloc);
    TEST_ASSERT_EQUAL(SN_OK, err);
    TEST_ASSERT_NOT_NULL(list);
    TEST_ASSERT_EQUAL(0, sn_cl_listGetSize(list));
    TEST_ASSERT_TRUE(sn_cl_listIsEmpty(list));
    sn_cl_listDestroy(list);
}

// ---------------------------------------------------------
void test_cl_crud_operations(void) {
    // create a new list
    snList* list = NULL;
    snError err = sn_cl_listNew(&list, g_malloc);

    // insert an item
    int item = 42;
    err = sn_cl_listInsert(list, &item);
    TEST_ASSERT_EQUAL(1, sn_cl_listGetSize(list));

    // test get item
    int* result = NULL;
    sn_cl_listGet(list, 0, (void**)&result);
    TEST_ASSERT_EQUAL(item, *result);

    // test get item at index beyond the list size
    err = sn_cl_listGet(list, 1, (void**)&result);
    TEST_ASSERT_NULL(result);
    TEST_ASSERT_EQUAL(SN_ERR_CL_LIST_GET, err);

    // test setting 2 items and getting the last one
    int item2 = 43;
    err = sn_cl_listInsert(list, &item2);
    sn_cl_listGet(list, 1, (void**)&result);
    TEST_ASSERT_EQUAL(item2, *result);

    // remove an item
    err = sn_cl_listRemove(list, &item);
    TEST_ASSERT_EQUAL(SN_OK, err);
    TEST_ASSERT_EQUAL(1, sn_cl_listGetSize(list));

    // removing an item that does not exist
    err = sn_cl_listRemove(list, &item);
    TEST_ASSERT_EQUAL(SN_ERR_CL_LIST_REMOVE, err);

    // removing item2 and test list is empty
    err = sn_cl_listRemove(list, &item2);
    TEST_ASSERT_EQUAL(SN_OK, err);

    // test list is empty
    TEST_ASSERT_TRUE(sn_cl_listIsEmpty(list));
}

// ---------------------------------------------------------
void test_cl_list_iterations(void) {
    // create a new list
    snList* list = NULL;
    snError err = sn_cl_listNew(&list, g_malloc);

    // insert some items
    int items[3] = {10, 11, 12};
    err = sn_cl_listInsert(list, &items[0]);
    err = sn_cl_listInsert(list, &items[1]);
    err = sn_cl_listInsert(list, &items[2]);

    // NOLINTNEXTLINE(readability-identifier-length)
    int i = 0;
    for (snListIterator* iter = sn_cl_listIterBegin(list);
         !sn_cl_listIterEnd(iter); sn_cl_listIterNext(iter)) {
        int* result = sn_cl_listIterGet(iter);
        TEST_ASSERT_EQUAL(items[i], *result);
        i++;
    }

    // test the number of iterations
    TEST_ASSERT_EQUAL(3, i);

    // destroy the list
    sn_cl_listDestroy(list);
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cl_list);
    RUN_TEST(test_cl_crud_operations);
    RUN_TEST(test_cl_list_iterations);
    return UNITY_END();
}
