/*
 * ex_job_basic.c
 * ---------------
 * Basic usage of the job and thread subsystems
 */

#include <stdio.h>

#include "aperture/error.h"
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal.h"
#include "aperture/pal/pal_core.h"
#include "aperture/pal/pal_job.h"

// it's kinda working with 1 or 2 threads
// but beyond that, it's definitely not working
// and I expect it's because of the way the job system is currently implemented
// address all data race conditions as specified in TODO.md
#define NUM_WORKER_THREADS 16

void f_job1(apJobContext *ctx) {
    const char *msg = (const char *)ctx->data;
    AP_LOG_INFO("%s: hello world: job id is %d: data contains message: %s",
                ctx->job_name, ctx->job_id, msg);
}

void f_job2(apJobContext *ctx) {
    const char *msg = (const char *)ctx->data;
    AP_LOG_INFO("%s: hello world: job id is %d: data contains message: %s",
                ctx->job_name, ctx->job_id, msg);
    AP_LOG_INFO(
        "%s: %d: I'll wait for a bit and then I'll stop the entire job machine",
        ctx->job_name, ctx->job_id);
    for (int i = 0; i < 100; i++) {
        AP_LOG_INFO("%s: %d: I'm still waiting ... %d", ctx->job_name,
                    ctx->job_id, i);
    }

    // this will give the signal to the job system to stop
    // all worker threads from processing any more jobs
    // until this is called the job system will keep running
    // ap_job_join() will wait for all worker threads to finish
    ap_job_halt();
}

apError test_main(void) {
    apError err;
    apMemoryAllocator *job_allocator = NULL;
    apMemoryAllocator *threadpool_allocator = NULL;

    // Initialize memory allocators
    err = ap_mem_allocNew(&job_allocator, AP_MALLOC_STDC);
    if (err != AP_OK) {
        ap_mem_allocDestroy(job_allocator);
        return err;
    }

    err = ap_mem_allocNew(&threadpool_allocator, AP_MALLOC_STDC);
    if (err != AP_OK) {
        ap_mem_allocDestroy(threadpool_allocator);
        return err;
    }

    // Initialize PAL
    err = ap_pal_init(NULL);  // use the default memory allocator
    if (err != AP_OK) {
        return err;
    }

    // initialize the job system
    err = ap_job_init(NUM_WORKER_THREADS, job_allocator, threadpool_allocator);
    if (err != AP_OK) {
        return err;
    }

    // schedule two jobs
    // err = ap_job_schedule(&f_job1, "should I fail?");
    err = ap_job_schedule(&(apJobScheduleParams){
        .func = f_job1, .id = 1, .name = "job1", .data = "should I fail?"});

    if (err != AP_OK) {
        return err;
    }
    err = ap_job_schedule(&(apJobScheduleParams){
        .func = f_job2, .id = 2, .name = "job2", .data = "no, you should not"});
    if (err != AP_OK) {
        return err;
    }

    // wait for all worker threads to finish
    ap_job_join();

    // shut down the job system
    ap_job_shutDown();

    // shut down the PAL system
    ap_pal_shutDown();

    // destroy memory allocators
    ap_mem_allocDestroy(job_allocator);
    ap_mem_allocDestroy(threadpool_allocator);

    return AP_OK;
}

int main(void) {
    test_main();
    return 0;
}
