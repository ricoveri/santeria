/*
 * ex_job_basic.c
 * ---------------
 * Basic usage of the job and thread subsystems
 */

#include <stdio.h>

#include "aperture/error.h"
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal_core.h"
#include "aperture/pal/pal_job.h"

#define NUM_WORKER_THREADS 16  // number of worker threads

void f_job1(snJobContext *ctx) {
    const char *msg = (const char *)ctx->data;
    SN_LOG_INFO("%s: hello world: job id is %d: data contains message: %s",
                ctx->job_name, ctx->job_id, msg);
}

void f_job2(snJobContext *ctx) {
    const char *msg = (const char *)ctx->data;
    SN_LOG_INFO("%s: hello world: job id is %d: data contains message: %s",
                ctx->job_name, ctx->job_id, msg);
    SN_LOG_INFO(
        "%s: %d: I'll wait for a bit and then I'll stop the entire job machine",
        ctx->job_name, ctx->job_id);
    for (int i = 0; i < 100; i++) {
        SN_LOG_INFO("%s: %d: I'm still waiting ... %d", ctx->job_name,
                    ctx->job_id, i);
    }

    // this will give the signal to the job system to stop
    // all worker threads from processing any more jobs
    // until this is called the job system will keep running
    // sn_job_join() will wait for all worker threads to finish
    sn_job_halt();
}

static snMemoryAllocator *pal_allocator = NULL;
static snMemoryAllocator *job_allocator = NULL;
static snMemoryAllocator *threadpool_allocator = NULL;

static void shutDown(void) {
    // shut down the job system
    sn_job_shutDown();

    // shut down the PAL system
    sn_pal_shutDown();

    // destroy memory allocators
    if (pal_allocator != NULL) {
        sn_mem_allocatorDestroy(pal_allocator);
    }
    if (job_allocator != NULL) {
        sn_mem_allocatorDestroy(job_allocator);
    }
    if (threadpool_allocator != NULL) {
        sn_mem_allocatorDestroy(threadpool_allocator);
    }
}

int main(void) {
    snError err;

    // Initialize memory allocators
    err = sn_mem_allocatorNew(&pal_allocator, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    err = sn_mem_allocatorNew(&job_allocator, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    err = sn_mem_allocatorNew(&threadpool_allocator, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    // Initialize PAL
    err = sn_pal_init(&(snPALInitParams){.core_allocator = pal_allocator,
                                         .gfx_allocator = pal_allocator});
    if (err != SN_OK) {
        shutDown();
        return err;
    }

    // initialize the job system
    err = sn_job_init(
        &(snJobInitParams){.num_workers = NUM_WORKER_THREADS,
                           .job_malloc = job_allocator,
                           .threadpool_malloc = threadpool_allocator});
    if (err != SN_OK) {
        shutDown();
        return err;
    }

    // schedule two jobs
    // err = sn_job_schedule(&f_job1, "should I fail?");
    err = sn_job_schedule(&(snJobScheduleParams){
        .func = f_job1, .id = 1, .name = "job1", .data = "should I fail?"});

    if (err != SN_OK) {
        shutDown();
        return err;
    }
    err = sn_job_schedule(&(snJobScheduleParams){
        .func = f_job2, .id = 2, .name = "job2", .data = "no, you should not"});
    if (err != SN_OK) {
        shutDown();
        return err;
    }

    // start running all jobs
    err = sn_job_start();
    if (err != SN_OK) {
        shutDown();
        return err;
    }

    // wait for all worker threads to finish
    sn_job_join();

    // shut down the whole thing
    shutDown();

    return 0;
}
