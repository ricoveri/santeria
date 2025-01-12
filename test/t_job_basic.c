/*
 * t_job_basic.c
 * ---------------
 * Basic tests for the job and thread subsystems
 */

// clang-format off
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_job.h"
#include "santeria/memory/memory.h"
#include "test.h"
// clang-format on

// setUp and tearDown are called before and after each test
// NOTE: these are mandatory functions for the test framework

snMemoryAllocator *mem_allocator = NULL;

// ---------------------------------------------------------
void setUp(void) {
    // This is run before EACH test
    sn_mem_allocatorNew(&mem_allocator, SN_MALLOC_TYPE_STDC);
    sn_pal_init(&(snPALInitParams){
        .core_allocator = mem_allocator,
        .gfx_allocator = mem_allocator,
    });  // use the default memory allocator
}

// ---------------------------------------------------------
void tearDown(void) {
    // This is run after EACH test
    sn_mem_allocatorDestroy(mem_allocator);
    sn_pal_shutDown();
}

void f_job1(snJobContext *ctx) {
    const char *msg = (const char *)ctx->data;
    printf("hello world from job1: job id is %d: data contains message: %s\n",
           ctx->job_id, msg);
}

void f_job2(snJobContext *ctx) {
    const char *msg = (const char *)ctx->data;
    printf("hello world from job2: job id is %d: data contains message: %s\n",
           ctx->job_id, msg);
    printf("I'll wait for a bit and then I'll stop the entire job machine\n");
    for (int i = 0; i < 100; i++) {
        printf("I'm still waiting ... %d\n", i);
    }

    // this will give the signal to the job system to stop
    // all worker threads from processing any more jobs
    // until this is called the job system will keep running
    // sn_job_join() will wait for all worker threads to finish
    sn_job_halt();
}

// ---------------------------------------------------------
// FIXME: work on this later
// void test_HelloWorld(void) {
//     // test basic parallel job execution

//     // initialize the job system
//     sn_job_init(2);

//     // schedule two jobs
//     sn_job_schedule(&f_job1, "should I fail?");
//     sn_job_schedule(&f_job2, "I hope not!");

//     // wait for all jobs to finish and shut down the job system
//     // this one will wait for all worker threads to finish
//     sn_job_join();

//     // ...after which we can shut down the job system
//     sn_job_shutDown();
// }

// ---------------------------------------------------------
// FIXME
int main(void) {
    UNITY_BEGIN();
    // RUN_TEST(test_HelloWorld);
    return UNITY_END();
}
