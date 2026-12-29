/*
 * Santería - A game engine in C
 * (c) 2024+ Alejandro Ricoveri

 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

/*
 * t_job_wake.c
 * ---------------
 * Tests for worker wakeup in the job and thread subsystems: idle workers
 * sleep on a condition and must wake on schedule and on halt.
 */

// clang-format off
#include <SDL3/SDL.h>

#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_job.h"
#include "santeria/pal/pal_thread.h"
#include "santeria/memory/memory.h"
#include "test.h"
// clang-format on

snMemoryAllocator *mem_allocator = NULL;
static snAtomicInt g_counter;

// ---------------------------------------------------------
void setUp(void) {
    sn_mem_allocatorNew(&mem_allocator, SN_MALLOC_TYPE_STDC);
    sn_pal_init(&(snPALInitParams){
        .core_allocator = mem_allocator,
        .gfx_allocator = mem_allocator,
    });
    sn_thread_atomicIntSet(&g_counter, 0);
}

// ---------------------------------------------------------
void tearDown(void) {
    sn_mem_allocatorDestroy(mem_allocator);
    sn_pal_shutDown();
}

// ---------------------------------------------------------
static void f_bump(snJobContext *ctx) {
    (void)ctx;
    sn_thread_atomicIntAdd(&g_counter, 1);
}

// ---------------------------------------------------------
static void initAndStart(void) {
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_init(&(snJobInitParams){
                                     .num_workers = 2,
                                     .job_malloc = mem_allocator,
                                     .threadpool_malloc = mem_allocator,
                                 }));
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_start());
}

// ---------------------------------------------------------
// a job scheduled while every worker sleeps must wake one of them
void test_ScheduleWakesSleepingWorker(void) {
    initAndStart();
    SDL_Delay(50);  // let both workers go to sleep on the empty queue

    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_schedule(&(snJobScheduleParams){
                                     .func = f_bump, .id = 1, .name = "bump"}));

    // wait (bounded) for the job to run
    for (int i = 0; i < 2000 && sn_thread_atomicIntGet(&g_counter) == 0; i++) {
        SDL_Delay(1);
    }
    TEST_ASSERT_EQUAL_INT(1, sn_thread_atomicIntGet(&g_counter));

    sn_job_halt();
    sn_job_join();
    sn_job_shutDown();
}

// ---------------------------------------------------------
// halting an idle pool must wake the sleeping workers so join returns
void test_HaltWakesIdlePool(void) {
    initAndStart();
    SDL_Delay(50);  // let both workers go to sleep on the empty queue

    sn_job_halt();
    sn_job_join();  // hangs if a worker is still asleep
    sn_job_shutDown();

    TEST_ASSERT_EQUAL_INT(0, sn_thread_atomicIntGet(&g_counter));
}

// ---------------------------------------------------------
// shutting down a running, idle pool without halt/join must not hang or
// touch a freed mutex (issue #55)
void test_ShutDownWithoutHalt(void) {
    initAndStart();
    SDL_Delay(50);  // let both workers go to sleep on the empty queue

    sn_job_shutDown();  // no halt, no join

    TEST_ASSERT_FALSE(sn_job_wasInit());
}

// ---------------------------------------------------------
// same, after the workers have actually run a job
void test_ShutDownAfterJobWithoutHalt(void) {
    initAndStart();

    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_schedule(&(snJobScheduleParams){
                                     .func = f_bump, .id = 1, .name = "bump"}));
    for (int i = 0; i < 2000 && sn_thread_atomicIntGet(&g_counter) == 0; i++) {
        SDL_Delay(1);
    }
    TEST_ASSERT_EQUAL_INT(1, sn_thread_atomicIntGet(&g_counter));

    sn_job_shutDown();  // no halt, no join

    TEST_ASSERT_FALSE(sn_job_wasInit());
}

// ---------------------------------------------------------
// shutting down a subsystem whose workers were never started
void test_ShutDownNeverStarted(void) {
    TEST_ASSERT_EQUAL_INT(SN_OK, sn_job_init(&(snJobInitParams){
                                     .num_workers = 2,
                                     .job_malloc = mem_allocator,
                                     .threadpool_malloc = mem_allocator,
                                 }));

    sn_job_shutDown();

    TEST_ASSERT_FALSE(sn_job_wasInit());
}

// ---------------------------------------------------------
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_ScheduleWakesSleepingWorker);
    RUN_TEST(test_HaltWakesIdlePool);
    RUN_TEST(test_ShutDownWithoutHalt);
    RUN_TEST(test_ShutDownAfterJobWithoutHalt);
    RUN_TEST(test_ShutDownNeverStarted);
    return UNITY_END();
}
