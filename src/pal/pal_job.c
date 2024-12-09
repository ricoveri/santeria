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

// FIXME: doc me
// FIXME: curate error handling
// FIXME: curate logging
// FIXME: curate memory management
// FIXME: debug and add/remove things as needed

// CONTINUEHERE: see above

// clang-format off
#include "aperture/pal/pal_job.h"
#include "aperture/log.h"
#include "aperture/pal/pal_thread.h"
#include "pal_internal.h"
// clang-format on

static apQueue *g_job_queue;       // job queue
static apBool g_job_init = false;  // job subsystem initialization flag

// ---------------------------------------------------------
apError ap_job_init(apUInt8 num_workers) {
    apError err;

    // verify PAL was initialized
    if (!ap_pal_wasInit()) {
        AP_RETURN_ERR(AP_ERR_PAL_JOB_INIT, "PAL not initialized");
    }

    AP_LOG_DEBUG("initializing job subsystem: num_workers=%d", num_workers);

    // create the job queue
    err = ap_cl_queueNew(&g_job_queue, g_pal_malloc);
    if (err != AP_OK) {
        return err;
    }
    AP_LOG_DEBUG("job queue created");

    // initialize the worker thread pool
    AP_LOG_DEBUG("initializing worker thread pool with %d workers",
                 num_workers);
    err = ap_threadpool_init(num_workers, g_job_queue);
    if (err != AP_OK) {
        return err;
    }
    AP_LOG_DEBUG("worker thread pool initialized");

    // set the job subsystem initialization flag
    g_job_init = true;

    // success
    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_job_wasInit(void) { return g_job_init; }

// ---------------------------------------------------------
// FIXME: potential critical section
static apError ap_job_purgeJobQueue(void) {
    apJob *job = NULL;
    apError err;

    AP_LOG_DEBUG("purging job queue: current number of outstanding jobs: %d",
                 ap_cl_queueSize(g_job_queue));
    // dequeue and delete all pending jobs
    while (true) {
        ap_cl_queueDequeue(g_job_queue, (void **)&job, g_pal_malloc);
        if (job) {
            // free the job
            AP_LOG_DEBUG("deallocating job: id: %d", job->id);
            ap_mem_free(g_pal_malloc, job);
            continue;
        }
        break;
    }

    // destroy the job queue
    err = ap_cl_queueDestroy(g_job_queue, g_pal_malloc);
    if (err != AP_OK) {
        return err;
    }
    AP_LOG_DEBUG("job queue purged");

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_job_shutDown(void) {
    AP_LOG_INFO("shutting down job subsystem");

    // shut down the worker thread subsystem
    AP_LOG_DEBUG("shutting down worker thread pool");
    ap_threadpool_shutDown();  // shut it down, don't mind the error

    // destroy the job queue
    ap_job_purgeJobQueue();

    // reset the job subsystem initialization flag
    g_job_init = false;

    // success
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_job_schedule(apJobFunc func, void *data) {
    apError err;  // error code
    apJob *job;   // job

    // verify job subsystem was initialized
    if (!g_job_init) {
        AP_RETURN_ERR(AP_ERR_PAL_JOB_INIT, "job subsystem not initialized");
    }

    // verify the worker thread subsystem is pumping jobs from the job queue
    if (ap_threadpool_hasHalted()) {
        AP_LOG_DEBUG("thread pool not started, starting worker threads ...");
        err = ap_threadpool_start();
        if (err != AP_OK) {
            return err;
        }
    }

    // create a new job
    err = ap_mem_malloc(g_pal_malloc, (void **)&job, sizeof(apJob));
    if (err != AP_OK) {
        return err;
    }

    // initialize the job
    job->func = func;
    job->data = data;

    // schedule the job
    // FIXME: easily a critical section
    err = ap_cl_queueEnqueue(g_job_queue, (void *)job, g_pal_malloc);
    if (err != AP_OK) {
        return err;
    }

    // success
    return AP_OK;
}

// ---------------------------------------------------------
void ap_job_join(void) { ap_threadpool_join(); }

// ---------------------------------------------------------
void ap_job_halt(void) { ap_threadpool_halt(); }
