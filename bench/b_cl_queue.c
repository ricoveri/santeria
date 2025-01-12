/*
 * b_cl_queue.c
 * ---------------
 * Benchmark: cl_queue
 */

#include "benchmark.h"
#include "santeria/collection/cl_queue.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_time.h"
#include "santeria/types.h"


static int pushitem = 0;
static int *popitem = NULL;
static snMemoryAllocator *queue_malloc = NULL;
static snMemoryAllocator *pal_malloc = NULL;
static snQueue *queue = NULL;

// ---------------------------------------------------------
static void b_cl_queue_setUp(void) {
    // Initialize memory allocators
    sn_mem_allocatorNew(&queue_malloc, SN_MALLOC_TYPE_STDC);
    sn_mem_allocatorNew(&pal_malloc, SN_MALLOC_TYPE_STDC);

    // Initialize PAL
    sn_pal_init(&(snPALInitParams){.core_allocator = pal_malloc,
                                   .gfx_allocator = pal_malloc});

    // Initialize the queue
    ap_cl_queueNew(&queue, queue_malloc);
}

// ---------------------------------------------------------
static void b_cl_queue_tearDown(void) {
    // Destroy the queue
    if (queue) {
        ap_cl_queueDestroy(queue);
    }

    // Destroy PAL
    sn_pal_shutDown();

    // Destroy memory allocators
    if (queue_malloc) {
        sn_mem_allocatorDestroy(queue_malloc);
    }
    if (pal_malloc) {
        sn_mem_allocatorDestroy(pal_malloc);
    }
}

// ---------------------------------------------------------
static void b_cl_queue_enqueue(void) { ap_cl_queueEnqueue(queue, &pushitem); }

// ---------------------------------------------------------
static void b_cl_queue_dequeue_setUp(void) {
    b_cl_queue_setUp();  // Run the setup function

    // Enqueue some items before running the benchmark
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
