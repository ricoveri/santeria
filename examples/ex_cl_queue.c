/*
 * ex_cl_queue.c
 * ---------------
 * Example of using the queue functions from the collection library.
 */

#include <stdio.h>

#include "aperture/collection/cl_queue.h"
#include "aperture/memory/memory.h"

static apQueue* queue = NULL;                // queue
static snMemoryAllocator* allocator = NULL;  // allocator

// ---------------------------------------------------------
static void shutDown(void) {
    // Destroy the queue
    if (queue != NULL) {
        ap_cl_queueDestroy(queue);
    }

    // Destroy the memory allocator
    if (allocator != NULL) {
        sn_mem_allocatorDestroy(allocator);
    }
}

int main(void) {
    snError err;  // err
    // NOLINTNEXTLINE(readability-identifier-length)
    int i;      // iterator
    int* item;  // item

    // Create a new memory allocator
    err = sn_mem_allocatorNew(&allocator, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    // Create a new queue
    err = ap_cl_queueNew(&queue, allocator);
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    // Enqueue some items
    for (i = 0; i < 10; i++) {
        ap_mem_malloc(allocator, (void**)&item, sizeof(int));
        *item = i;
        err = ap_cl_queueEnqueue(queue, item);
        if (err != SN_OK) {
            shutDown();
            return -1;
        }
        printf(">> Enqueued item: %d: queue size: %d\n", *item,
               ap_cl_queueSize(queue));
    }

    // Dequeue some items
    for (i = 0; i < 10; i++) {
        err = ap_cl_queueDequeue(queue, (void**)&item);
        if (err != SN_OK) {
            shutDown();
            return -1;
        }
        printf("<< Dequeued item: %d: queue size: %d\n", *item,
               ap_cl_queueSize(queue));
        SN_MEM_FREE(allocator, item);
    }

    // Check if the queue is empty
    if (ap_cl_queueIsEmpty(queue)) {
        printf("Queue is empty\n");
    } else {
        printf("Queue is not empty\n");
    }

    shutDown();
    return 0;
}
