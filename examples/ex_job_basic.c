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

#define NUM_WORKER_THREADS 16  // number of worker threads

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

static apMemoryAllocator *pal_allocator = NULL;
static apMemoryAllocator *job_allocator = NULL;
static apMemoryAllocator *threadpool_allocator = NULL;

static void shutDown(void) {
    // shut down the job system
    ap_job_shutDown();

    // shut down the PAL system
    ap_pal_shutDown();

    // destroy memory allocators
    if (pal_allocator != NULL) {
        ap_mem_allocDestroy(pal_allocator);
    }
    if (job_allocator != NULL) {
        ap_mem_allocDestroy(job_allocator);
    }
    if (threadpool_allocator != NULL) {
        ap_mem_allocDestroy(threadpool_allocator);
    }
}

int main(void) {
    apError err;

    // Initialize memory allocators
    err = ap_mem_allocNew(&pal_allocator, AP_MALLOC_STDC);
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

    err = ap_mem_allocNew(&job_allocator, AP_MALLOC_STDC);
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

    err = ap_mem_allocNew(&threadpool_allocator, AP_MALLOC_STDC);
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

    // Initialize PAL
    err = ap_pal_init(&(apPALInitParams){.core_allocator = pal_allocator,
                                         .gfx_allocator = pal_allocator});
    if (err != AP_OK) {
        shutDown();
        return err;
    }

    // initialize the job system
    err = ap_job_init(
        &(apJobInitParams){.num_workers = NUM_WORKER_THREADS,
                           .job_malloc = job_allocator,
                           .threadpool_malloc = threadpool_allocator});
    if (err != AP_OK) {
        shutDown();
        return err;
    }

    // schedule two jobs
    // err = ap_job_schedule(&f_job1, "should I fail?");
    err = ap_job_schedule(&(apJobScheduleParams){
        .func = f_job1, .id = 1, .name = "job1", .data = "should I fail?"});

    if (err != AP_OK) {
        shutDown();
        return err;
    }
    err = ap_job_schedule(&(apJobScheduleParams){
        .func = f_job2, .id = 2, .name = "job2", .data = "no, you should not"});
    if (err != AP_OK) {
        shutDown();
        return err;
    }

    // start running all jobs
    err = ap_job_start();
    if (err != AP_OK) {
        shutDown();
        return err;
    }

    // wait for all worker threads to finish
    ap_job_join();

    // shut down the whole thing
    shutDown();

    return 0;
}
