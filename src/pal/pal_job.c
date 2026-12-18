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
 * pal_job.c
 * ---------------
 * PAL: Job subsystem
 */

#include <SDL3/SDL.h>
#include <stdio.h>

// clang-format off
#include "santeria/log.h"
#include "santeria/collection/cl_queue.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_job.h"
#include "santeria/pal/pal_thread.h"
// clang-format on

static snQueue *g_job_queue = NULL;  // job queue
static snBool g_job_init = false;    // job subsystem initialization flag
static snMemoryAllocator *g_job_malloc = NULL;  // job memory allocator
static snMutex *g_jobqueue_mutex = NULL;        // job mutex

// ---------------------------------------------------------
snError sn_job_init(snJobInitParams *params) {
    snError err;

    // sanity checks
    SN_ASSERT(params != NULL);
    SN_ASSERT(params->job_malloc != NULL);
    SN_ASSERT(params->threadpool_malloc != NULL);
    SN_ASSERT(params->num_workers > 0);
    SN_ASSERT(sn_pal_wasInit());

    // set the memory allocator
    g_job_malloc = params->job_malloc;

    SN_LOG_DEBUG("job: initializing job subsystem: num_workers=%d",
                 params->num_workers);

    // initialize the worker thread pool
    err = sn_threadpool_init(
        &(snThreadInitParams){.num_workers = params->num_workers,
                              .malloc = params->threadpool_malloc});
    if (err != SN_OK) {
        return err;
    }

    // create the job queue mutex
    err = sn_thread_mutexNew(&g_jobqueue_mutex);
    if (err != SN_OK) {
        return err;
    }

    // create the job queue
    err = sn_cl_queueNew(&g_job_queue, g_job_malloc);
    if (err != SN_OK) {
        return err;
    }
    SN_LOG_DEBUG("job: job queue created");

    // set the job subsystem initialization flag
    g_job_init = true;

    // success
    return SN_OK;
}

// ---------------------------------------------------------
snJob *sn_job_dequeue(void) {
    snJob *job = NULL;

    // sanity checks
    SN_ASSERT(g_job_init == true);
    SN_ASSERT(g_job_queue != NULL);
    SN_ASSERT(g_job_malloc != NULL);
    SN_ASSERT(g_jobqueue_mutex != NULL);
    SN_ASSERT(sn_pal_wasInit());

    // mutex lock
    // ------------------
    sn_thread_mutexLock(g_jobqueue_mutex);

    // sleep until there is a job or the worker pool is halted; the predicate
    // is rechecked after every wakeup (wakeups can be spurious)
    while (sn_cl_queueIsEmpty(g_job_queue) && !sn_threadpool_hasHalted()) {
        sn_threadpool_waitForWork(g_jobqueue_mutex);
    }

    // dequeue a job (job stays NULL if we were woken by a halt)
    if (!sn_cl_queueIsEmpty(g_job_queue)) {
        sn_cl_queueDequeue(g_job_queue, (void **)&job);
    }

    // ------------------
    // mutex unlock
    sn_thread_mutexUnlock(g_jobqueue_mutex);

    // return the job
    return job;
}

// ---------------------------------------------------------
void sn_job_destroy(snJob *job) {
    // sanity checks
    SN_ASSERT(g_job_init == true);
    SN_ASSERT(g_job_queue != NULL);
    SN_ASSERT(g_job_malloc != NULL);
    SN_ASSERT(g_jobqueue_mutex != NULL);
    SN_ASSERT(sn_pal_wasInit());

    // free the job
    SN_MEM_FREE(g_job_malloc, job);
}

// ---------------------------------------------------------
snBool sn_job_wasInit(void) { return g_job_init; }

// ---------------------------------------------------------
static void sn_job_purgeJobQueue(void) {
    snJob *job = NULL;

    if (!g_job_queue || !g_job_malloc) {
        SN_LOG_DEBUG("job: job queue not initialized, nothing to purge ...");
        return;
    }

    SN_LOG_DEBUG(
        "job: purging job queue: current number of outstanding jobs: %d",
        sn_cl_queueSize(g_job_queue));
    // dequeue and delete all pending jobs
    while (true) {
        sn_cl_queueDequeue(g_job_queue, (void **)&job);
        if (job) {
            // free the job
            SN_LOG_DEBUG("job: deallocating job: id: %d", job->id);
            SN_MEM_FREE(g_job_malloc, job);
            continue;
        }
        break;
    }

    // destroy the job queue
    sn_cl_queueDestroy(g_job_queue);
    SN_LOG_DEBUG("job: job queue purged");
}

// ---------------------------------------------------------
void sn_job_shutDown(void) {
    SN_LOG_INFO("job: shutting down job subsystem");

    // stop and join the workers before freeing anything they use. Workers
    // can only have been started if init succeeded (see sn_job_start). The
    // flag is cleared under the queue mutex, which is the one workers sleep
    // on, so none of them can miss the wakeup.
    if (g_job_init) {
        sn_thread_mutexLock(g_jobqueue_mutex);
        if (!sn_threadpool_hasHalted()) {
            sn_threadpool_halt();
        }
        sn_thread_mutexUnlock(g_jobqueue_mutex);

        sn_threadpool_join();
    }

    // destroy the job queue mutex
    if (g_jobqueue_mutex) {
        sn_thread_mutexFree(g_jobqueue_mutex);
    }

    // shut down the worker thread subsystem
    sn_threadpool_shutDown();  // shut it down, don't mind the error

    // destroy the job queue
    sn_job_purgeJobQueue();

    // reset all global variables
    g_job_init = false;       // reset the job initialization flag
    g_job_queue = NULL;       // reset the job queue
    g_jobqueue_mutex = NULL;  // reset the job queue mutex
    g_job_malloc = NULL;      // reset the job memory allocator
}

// ---------------------------------------------------------
snError sn_job_schedule(snJobScheduleParams *params) {
    snError err;  // error code
    snJob *job;   // job

    // sanity checks
    SN_ASSERT(g_job_init == true);
    SN_ASSERT(g_job_queue != NULL);
    SN_ASSERT(g_job_malloc != NULL);
    SN_ASSERT(g_jobqueue_mutex != NULL);
    SN_ASSERT(sn_pal_wasInit());

    // create a new job
    err = sn_mem_malloc(g_job_malloc, (void **)&job, sizeof(snJob));
    if (err != SN_OK) {
        SN_MEM_FREE(g_job_malloc, job);  // free the job
        return err;
    }

    // initialize the job
    job->func = params->func;  // function to execute
    job->data = params->data;  // data to pass to the function
    job->id = params->id;      // job id
    // copy the job name
    (void)snprintf(job->name, SN_JOB_NAME_MAX_LEN, "%s", params->name);

    // mutex lock
    // ------------------
    sn_thread_mutexLock(g_jobqueue_mutex);

    // schedule the job
    err = sn_cl_queueEnqueue(g_job_queue, (void *)job);

    // ------------------
    // mutex unlock
    sn_thread_mutexUnlock(g_jobqueue_mutex);

    if (err != SN_OK) {
        SN_MEM_FREE(g_job_malloc, job);  // free the job
        return err;
    }

    // wake a worker sleeping for work
    sn_threadpool_notifyWork();

    // success
    return SN_OK;
}

// ---------------------------------------------------------
void sn_job_join(void) {
    // sanity checks
    SN_ASSERT(g_job_init == true);
    SN_ASSERT(g_job_queue != NULL);
    SN_ASSERT(g_job_malloc != NULL);
    SN_ASSERT(g_jobqueue_mutex != NULL);
    SN_ASSERT(sn_pal_wasInit());

    SN_LOG_DEBUG("job: waiting for all jobs to finish ...");

    sn_threadpool_join();
}

// ---------------------------------------------------------
void sn_job_halt(void) {
    // sanity checks
    SN_ASSERT(g_job_init == true);
    SN_ASSERT(g_job_queue != NULL);
    SN_ASSERT(g_job_malloc != NULL);
    SN_ASSERT(g_jobqueue_mutex != NULL);
    SN_ASSERT(sn_pal_wasInit());

    // clear the active flag under the queue mutex: workers check it under
    // the same mutex before sleeping, so none can miss the wakeup
    sn_thread_mutexLock(g_jobqueue_mutex);
    sn_threadpool_halt();
    sn_thread_mutexUnlock(g_jobqueue_mutex);
}

// ---------------------------------------------------------
snError sn_job_start() {
    snError err = SN_OK;

    // sanity checks
    SN_ASSERT(g_job_init == true);
    SN_ASSERT(g_job_queue != NULL);
    SN_ASSERT(g_job_malloc != NULL);
    SN_ASSERT(g_jobqueue_mutex != NULL);
    SN_ASSERT(sn_pal_wasInit());

    SN_LOG_DEBUG(
        "job: starting job subsystem: all previouly scheduled jobs "
        "will be executed");
    SN_LOG_DEBUG("job: number of scheduled jobs: %d",
                 sn_cl_queueSize(g_job_queue));

    // verify the worker thread subsystem is pumping jobs from the job queue
    if (sn_threadpool_hasHalted()) {
        err = sn_threadpool_start();
        if (err != SN_OK) {
            return err;
        }
    }

    return err;
}
