/*
 * b_cl_queue.c
 * ---------------
 * Benchmark: cl_queue
 */

#include "aperture/collection/cl_queue.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal_core.h"
#include "aperture/pal/pal_time.h"
#include "aperture/types.h"
#include "benchmark.h"

static int pushitem = 0;
static int *popitem = NULL;
static apMemoryAllocator *stdc_malloc = NULL;
static apQueue *queue = NULL;

// ---------------------------------------------------------
static void b_cl_queue_setUp(void) {
    // This is run before EACH test
    ap_mem_allocNew(&stdc_malloc, AP_MALLOC_STDC);
    ap_cl_queueNew(&queue, stdc_malloc);
}

// ---------------------------------------------------------
static void b_cl_queue_tearDown(void) {
    // This is run after EACH test
    ap_cl_queueDestroy(queue);
    ap_mem_allocDestroy(stdc_malloc);
}

// ---------------------------------------------------------
static void b_cl_queue_enqueue(void) { ap_cl_queueEnqueue(queue, &pushitem); }

// ---------------------------------------------------------
static void b_cl_queue_dequeue_setUp(void) {
    b_cl_queue_setUp();  // Run the setup function
    for (int i = 0; i < BENCH_ITERATIONS; ++i) {
        ap_cl_queueEnqueue(queue, &pushitem);
    }
}

// ---------------------------------------------------------
static void b_cl_queue_dequeue(void) {
    ap_cl_queueDequeue(queue, (void **)&popitem);
}

int main(void) {
    BENCH_RUN_EX(b_cl_queue_setUp, b_cl_queue_tearDown, b_cl_queue_enqueue);
    BENCH_RUN_EX(b_cl_queue_dequeue_setUp, b_cl_queue_tearDown,
                 b_cl_queue_dequeue)
    return 0;
}
