/*
 * Aperture - A simple game engine in C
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
 * pal_job.c
 * ---------------
 * PAL: Job subsystem
 */

#include <stdio.h>

// clang-format off
#include "aperture/pal/pal_job.h"
#include "aperture/collection/cl_queue.h"
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal_core.h"
#include "aperture/pal/pal_thread.h"
#include "pal_internal.h"
// clang-format on

static apQueue *g_job_queue = NULL;  // job queue
static apBool g_job_init = false;    // job subsystem initialization flag
static apMemoryAllocator *g_job_malloc = NULL;  // job memory allocator
static apMutex *g_jobqueue_mutex = NULL;        // job mutex

// ---------------------------------------------------------
apError ap_job_init(apJobInitParams *params) {
    apError err;

    // sanity checks
    AP_ASSERT(params != NULL);
    AP_ASSERT(params->job_malloc != NULL);
    AP_ASSERT(params->threadpool_malloc != NULL);
    AP_ASSERT(params->num_workers > 0);
    AP_ASSERT(ap_pal_wasInit());

    // set the memory allocator
    g_job_malloc = params->job_malloc;

    AP_LOG_DEBUG("job: initializing job subsystem: num_workers=%d",
                 params->num_workers);

    // initialize the worker thread pool
    err = ap_threadpool_init(
        &(apThreadInitParams){.num_workers = params->num_workers,
                              .malloc = params->threadpool_malloc});
    if (err != AP_OK) {
        return err;
    }

    // create the job queue mutex
    err = ap_thread_mutexNew(&g_jobqueue_mutex);
    if (err != AP_OK) {
        return err;
    }

    // create the job queue
    err = ap_cl_queueNew(&g_job_queue, g_job_malloc);
    if (err != AP_OK) {
        return err;
    }
    AP_LOG_DEBUG("job: job queue created");

    // set the job subsystem initialization flag
    g_job_init = true;

    // success
    return AP_OK;
}

// ---------------------------------------------------------
apJob *ap_job_dequeue(void) {
    apJob *job = NULL;

    // sanity checks
    AP_ASSERT(g_job_init == true);
    AP_ASSERT(g_job_queue != NULL);
    AP_ASSERT(g_job_malloc != NULL);
    AP_ASSERT(g_jobqueue_mutex != NULL);
    AP_ASSERT(ap_pal_wasInit());

    // mutex lock
    // ------------------
    ap_thread_mutexLock(g_jobqueue_mutex);

    // dequeue a job
    ap_cl_queueDequeue(g_job_queue, (void **)&job);

    // ------------------
    // mutex unlock
    ap_thread_mutexUnlock(g_jobqueue_mutex);

    // return the job
    return job;
}

// ---------------------------------------------------------
void ap_job_destroy(apJob *job) {
    // sanity checks
    AP_ASSERT(g_job_init == true);
    AP_ASSERT(g_job_queue != NULL);
    AP_ASSERT(g_job_malloc != NULL);
    AP_ASSERT(g_jobqueue_mutex != NULL);
    AP_ASSERT(ap_pal_wasInit());

    // free the job
    AP_MEM_FREE(g_job_malloc, job);
}

// ---------------------------------------------------------
apBool ap_job_wasInit(void) { return g_job_init; }

// ---------------------------------------------------------
static void ap_job_purgeJobQueue(void) {
    apJob *job = NULL;

    if (!g_job_queue || !g_job_malloc) {
        AP_LOG_DEBUG("job: job queue not initialized, nothing to purge ...");
        return;
    }

    AP_LOG_DEBUG(
        "job: purging job queue: current number of outstanding jobs: %d",
        ap_cl_queueSize(g_job_queue));
    // dequeue and delete all pending jobs
    while (true) {
        ap_cl_queueDequeue(g_job_queue, (void **)&job);
        if (job) {
            // free the job
            AP_LOG_DEBUG("job: deallocating job: id: %d", job->id);
            AP_MEM_FREE(g_job_malloc, job);
            continue;
        }
        break;
    }

    // destroy the job queue
    ap_cl_queueDestroy(g_job_queue);
    AP_LOG_DEBUG("job: job queue purged");
}

// ---------------------------------------------------------
void ap_job_shutDown(void) {
    AP_LOG_INFO("job: shutting down job subsystem");

    // shut down the worker thread subsystem
    ap_threadpool_shutDown();  // shut it down, don't mind the error

    // destroy the job queue
    ap_job_purgeJobQueue();

    // destroy the job queue mutex
    ap_thread_mutexFree(g_jobqueue_mutex);

    // reset all global variables
    g_job_init = false;       // reset the job initialization flag
    g_job_queue = NULL;       // reset the job queue
    g_jobqueue_mutex = NULL;  // reset the job queue mutex
    g_job_malloc = NULL;      // reset the job memory allocator
}

// ---------------------------------------------------------
apError ap_job_schedule(apJobScheduleParams *params) {
    apError err;  // error code
    apJob *job;   // job

    // sanity checks
    AP_ASSERT(g_job_init == true);
    AP_ASSERT(g_job_queue != NULL);
    AP_ASSERT(g_job_malloc != NULL);
    AP_ASSERT(g_jobqueue_mutex != NULL);
    AP_ASSERT(ap_pal_wasInit());

    // create a new job
    err = ap_mem_malloc(g_job_malloc, (void **)&job, sizeof(apJob));
    if (err != AP_OK) {
        AP_MEM_FREE(g_job_malloc, job);  // free the job
        return err;
    }

    // initialize the job
    job->func = params->func;  // function to execute
    job->data = params->data;  // data to pass to the function
    job->id = params->id;      // job id
    // copy the job name
    (void)snprintf(job->name, AP_JOB_NAME_MAX_LEN, "%s", params->name);

    // mutex lock
    // ------------------
    ap_thread_mutexLock(g_jobqueue_mutex);

    // schedule the job
    err = ap_cl_queueEnqueue(g_job_queue, (void *)job);

    // ------------------
    // mutex unlock
    ap_thread_mutexUnlock(g_jobqueue_mutex);

    if (err != AP_OK) {
        AP_MEM_FREE(g_job_malloc, job);  // free the job
        return err;
    }

    // success
    return AP_OK;
}

// ---------------------------------------------------------
void ap_job_join(void) {
    // sanity checks
    AP_ASSERT(g_job_init == true);
    AP_ASSERT(g_job_queue != NULL);
    AP_ASSERT(g_job_malloc != NULL);
    AP_ASSERT(g_jobqueue_mutex != NULL);
    AP_ASSERT(ap_pal_wasInit());

    AP_LOG_DEBUG("job: waiting for all jobs to finish ...");

    ap_threadpool_join();
}

// ---------------------------------------------------------
void ap_job_halt(void) {
    // sanity checks
    AP_ASSERT(g_job_init == true);
    AP_ASSERT(g_job_queue != NULL);
    AP_ASSERT(g_job_malloc != NULL);
    AP_ASSERT(g_jobqueue_mutex != NULL);
    AP_ASSERT(ap_pal_wasInit());

    ap_threadpool_halt();
}

// ---------------------------------------------------------
apError ap_job_start() {
    apError err = AP_OK;

    // sanity checks
    AP_ASSERT(g_job_init == true);
    AP_ASSERT(g_job_queue != NULL);
    AP_ASSERT(g_job_malloc != NULL);
    AP_ASSERT(g_jobqueue_mutex != NULL);
    AP_ASSERT(ap_pal_wasInit());

    AP_LOG_DEBUG(
        "job: starting job subsystem: all previouly scheduled jobs "
        "will be executed");
    AP_LOG_DEBUG("job: number of scheduled jobs: %d",
                 ap_cl_queueSize(g_job_queue));

    // verify the worker thread subsystem is pumping jobs from the job queue
    if (ap_threadpool_hasHalted()) {
        err = ap_threadpool_start();
        if (err != AP_OK) {
            return err;
        }
    }

    return err;
}
