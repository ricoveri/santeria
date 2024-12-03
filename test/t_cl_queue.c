/*
 * t_cl_queue.c
 * ---------------
 * Standard queue test file
 */

#include "aperture/collection/cl_queue.h"
#include "aperture/collection/collection.h"
#include "aperture/error.h"
#include "aperture/memory/memory.h"
#include "test.h"
#include "unity/unity_internals.h"

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

static apMemoryAllocator* allocator;

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
    ap_mem_allocNew(&allocator, AP_MALLOC_STDC);
}

// ---------------------------------------------------------
void tearDown(void) {
    // This is run after EACH test
    ap_mem_allocDestroy(allocator);
}

// ---------------------------------------------------------
void test_cl_queueNew(void) {
    apQueue* queue;
    apMemoryAllocator* nullAllocator = NULL;

    // test creating a queue with a NULL allocator
    ap_mem_allocNew(&nullAllocator, AP_MALLOC_NULL);
    apError err = ap_cl_queueNew(&queue, nullAllocator);
    TEST_ASSERT_EQUAL(AP_ERR_CL_QUEUE_NEW, err);
}

// ---------------------------------------------------------
void test_cl_queueDestroy(void) {
    apQueue* queue = NULL;
    apError err;

    // test destroying a NULL queue
    err = ap_cl_queueDestroy(queue, allocator);
    TEST_ASSERT_EQUAL(AP_ERR_CL_QUEUE_DESTROY, err);
}

// ---------------------------------------------------------
void test_cl_queueConsistency(void) {
    apQueue* queue;
    apError err;
    int* i = NULL;

    // create a new queue
    ap_cl_queueNew(&queue, allocator);

    // enqueue many items
    for (int j = 0; j < 100; j++) {
        ap_mem_malloc(allocator, (void**)&i, sizeof(int));
        ap_cl_queueEnqueue(queue, i, allocator);
    }

    // check the size
    TEST_ASSERT_EQUAL(ap_cl_queueSize(queue), 100);

    // dequeue all items
    for (int j = 0; j < 100; j++) {
        ap_cl_queueDequeue(queue, (void**)&i, allocator);
        ap_mem_free(allocator, i);
    }

    // check the size
    TEST_ASSERT_EQUAL(ap_cl_queueSize(queue), 0);

    // destroy the queue
    ap_cl_queueDestroy(queue, allocator);
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cl_queueNew);
    RUN_TEST(test_cl_queueDestroy);
    RUN_TEST(test_cl_queueConsistency);
    return UNITY_END();
}
