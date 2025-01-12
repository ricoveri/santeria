/*
 * t_cl_queue.c
 * ---------------
 * Standard queue test file
 */

#include "santeria/collection/cl_queue.h"
#include "santeria/error.h"
#include "santeria/memory/memory.h"
#include "test.h"

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

static snMemoryAllocator* allocator;

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
    sn_mem_allocatorNew(&allocator, SN_MALLOC_TYPE_STDC);
}

// ---------------------------------------------------------
void tearDown(void) {
    // This is run after EACH test
    sn_mem_allocatorDestroy(allocator);
}

// ---------------------------------------------------------
void test_cl_queueNew(void) {
    snQueue* queue;
    snMemoryAllocator* nullAllocator = NULL;

    // test creating a queue with a NULL allocator
    sn_mem_allocatorNew(&nullAllocator, SN_MALLOC_TYPE_NULL);
    snError err = ap_cl_queueNew(&queue, nullAllocator);
    TEST_ASSERT_EQUAL(SN_ERR_CL_QUEUE_NEW, err);
}

// ---------------------------------------------------------
void test_cl_queueConsistency(void) {
    snQueue* queue;
    snError err;
    int* i = NULL;

    // create a new queue
    ap_cl_queueNew(&queue, allocator);

    // enqueue many items
    for (int j = 0; j < 100; j++) {
        sn_mem_malloc(allocator, (void**)&i, sizeof(int));
        ap_cl_queueEnqueue(queue, i);
    }

    // check the size
    TEST_ASSERT_EQUAL(ap_cl_queueSize(queue), 100);

    // dequeue all items
    for (int j = 0; j < 100; j++) {
        ap_cl_queueDequeue(queue, (void**)&i);
        SN_MEM_FREE(allocator, i);
    }

    // check the size
    TEST_ASSERT_EQUAL(ap_cl_queueSize(queue), 0);

    // destroy the queue
    ap_cl_queueDestroy(queue);
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_cl_queueNew);
    RUN_TEST(test_cl_queueConsistency);
    return UNITY_END();
}
