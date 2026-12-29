/*
 * t_job_wait.c
 * ---------------
 * Test cases for sn_job_waitFor
 */

// clang-format off
#include <SDL3/SDL.h>

#include "santeria/error.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_job.h"
#include "santeria/pal/pal_thread.h"
#include "test.h"
// clang-format on

static snMemoryAllocator* g_allocator = NULL;
static snAtomicInt g_counter;
static snAtomicInt g_release;    // lets f_block return
static snAtomicInt g_blocking;   // f_block is running
static snAtomicInt g_jobResult;  // what a job got from sn_job_waitFor

// ---------------------------------------------------------
void setUp(void) {
    sn_mem_allocatorNew(&g_allocator, SN_MALLOC_TYPE_STDC);
    sn_pal_init(&(snPALInitParams){
        .core_allocator = g_allocator,
        .gfx_allocator = g_allocator,
    });
    sn_thread_atomicIntSet(&g_counter, 0);
    sn_thread_atomicIntSet(&g_release, 0);
    sn_thread_atomicIntSet(&g_blocking, 0);
    sn_thread_atomicIntSet(&g_jobResult, -1);
}

// ---------------------------------------------------------
void tearDown(void) {
    sn_job_shutDown();
    sn_mem_allocatorDestroy(g_allocator);
    sn_pal_shutDown();
}

// ---------------------------------------------------------
static void init(snUInt8 workers) {
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_init(&(snJobInitParams){
                                     .num_workers = workers,
                                     .job_malloc = g_allocator,
                                     .threadpool_malloc = g_allocator,
                                 }));
}

// ---------------------------------------------------------
static void schedule(snJobFunc func, snJobID id) {
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_schedule(&(snJobScheduleParams){
                                     .func = func, .id = id, .name = "job"}));
}

// ---------------------------------------------------------
static void f_bump(snJobContext* ctx) {
    (void)ctx;
    SDL_Delay(5);
    sn_thread_atomicIntAdd(&g_counter, 1);
}

// ---------------------------------------------------------
static void f_block(snJobContext* ctx) {
    (void)ctx;
    sn_thread_atomicIntSet(&g_blocking, 1);
    while (sn_thread_atomicIntGet(&g_release) == 0) {
        SDL_Delay(1);
    }
}

// ---------------------------------------------------------
static void f_waits(snJobContext* ctx) {
    (void)ctx;
    sn_thread_atomicIntSet(&g_jobResult, (snInt32)sn_job_waitFor(1, 2));
}

// ---------------------------------------------------------
void test_WaitsOnlyForListedJobs(void) {
    init(2);
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_start());
    schedule(f_block, 9);
    schedule(f_bump, 1);
    schedule(f_bump, 2);

    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_waitFor(2, 1, 2));
    TEST_ASSERT_EQUAL_INT(2, sn_thread_atomicIntGet(&g_counter));

    sn_thread_atomicIntSet(&g_release, 1);
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_waitFor(1, 9));
}

// ---------------------------------------------------------
void test_SharedAndUnknownIDs(void) {
    init(2);
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_start());
    for (int i = 0; i < 5; i++) {
        schedule(f_bump, 3);
    }

    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_waitFor(1, 3));
    TEST_ASSERT_EQUAL_INT(5, sn_thread_atomicIntGet(&g_counter));
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_waitFor(1, 1234));
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_waitFor(0));
}

// ---------------------------------------------------------
void test_WaitFromJobFails(void) {
    init(1);
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_start());
    schedule(f_waits, 1);

    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_waitFor(1, 1));
    TEST_ASSERT_EQUAL_INT(SN_ERR_PAL_JOB_WAIT_IN_JOB,
                          sn_thread_atomicIntGet(&g_jobResult));
}

// ---------------------------------------------------------
void test_WaitBeforeStartFails(void) {
    init(1);
    schedule(f_bump, 1);

    TEST_ASSERT_EQUAL_INT(SN_ERR_PAL_JOB_WAIT, sn_job_waitFor(1, 1));
}

// ---------------------------------------------------------
void test_WaitAfterHalt(void) {
    init(1);
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_start());
    schedule(f_block, 9);
    while (sn_thread_atomicIntGet(&g_blocking) == 0) {
        SDL_Delay(1);
    }
    schedule(f_bump, 1);  // stuck behind the blocking job
    sn_job_halt();

    TEST_ASSERT_EQUAL_INT(SN_ERR_PAL_JOB_WAIT, sn_job_waitFor(1, 1));

    // a job that is already running still finishes
    sn_thread_atomicIntSet(&g_release, 1);
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_waitFor(1, 9));
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_WaitsOnlyForListedJobs);
    RUN_TEST(test_SharedAndUnknownIDs);
    RUN_TEST(test_WaitFromJobFails);
    RUN_TEST(test_WaitBeforeStartFails);
    RUN_TEST(test_WaitAfterHalt);
    return UNITY_END();
}
