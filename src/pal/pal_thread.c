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
 * pal_thread.c
 * ---------------
 * PAL: Thread pool subsystem
 */

// FIXME: doc me
// FIXME: curate error handling
// FIXME: curate logging
// FIXME: curate memory management
// FIXME: debug and add/remove things as needed
// FIXME: doc me

#include <stdio.h>

// clang-format off
#include "aperture/memory/memory.h"
#include "aperture/pal/pal_job.h"
#include "aperture/pal/pal_thread.h"
#include "pal/pal_internal.h"
#include "pal_internal.h"
// clang-format on

#define AP_THREAD_WORKER_NAME_MAX_LEN 32
#define AP_THREAD_MAX_WORKERS 32

/**
 * @typedef apWorkerThread
 * @brief A structure representing a worker thread in the Aperture library.
 */
typedef struct apWorkerThread {
    SDL_Thread *thread;
    char name[AP_THREAD_WORKER_NAME_MAX_LEN];
} apWorkerThread;

// FIXME: critical sections already
// - the job queue itself
// - the PAL memory allocator itself
// - the active flag

static apWorkerThread *g_worker_pool[AP_THREAD_MAX_WORKERS] = {0};
static apUInt8 g_threadpool_num_workers = 0;
static apQueue *g_threadpool_job_queue;  // job queue
static apBool g_threadpool_isActive = false;

// ---------------------------------------------------------
static apBool inline ap_threadpool_isActive(void) {
    return g_threadpool_isActive;
}

// ---------------------------------------------------------
static void inline ap_threadpool_setActive(apBool active) {
    g_threadpool_isActive = active;
}

APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-parameter")
/**
 * @brief Function executed by each thread in the thread pool.
 *
 * This function is the entry point for threads in the thread pool. It is
 * responsible for executing tasks passed to it via the `data` parameter.
 *
 * @param data Pointer to the data required by the thread to perform its task.
 *             This could be a structure containing task-specific information.
 *
 * @return An integer status code indicating the result of the thread's
 * execution. Typically, 0 indicates success, while non-zero values indicate
 * failure.
 */
// NOLINTNEXTLINE(misc-unused-parameters)
static int ap_threadpool_fn(void *data) {
    // FIXME: doc me
    apJob *job;
    apJobContext job_ctx;

    // worker loop
    // FIXME: infinite loop at the moment
    // FIXME: crit section here
    while (ap_threadpool_isActive()) {
        // get a job from the queue
        // FIXME: crit section here
        ap_cl_queueDequeue(g_threadpool_job_queue, (void **)&job, g_pal_malloc);

        if (job) {
            // set the job context
            job_ctx.job_id = job->id;
            job_ctx.data = job->data;

            // execute the job
            job->func(&job_ctx);

            // free the job
            // FIXME: what if the job is NULL?
            // FIXME: what if it fails to deallocate the job?
            // FIXME: crit section here
            // FIXME: thread should have its own allocator instead
            ap_mem_free(g_pal_malloc, job);
        }

        // FIXME: I must not be here
        // FIXME: I must return or break on some condition
        break;
    }

    return 0;
}
APERTURE_CLANG_SUPPRESS_WARNING_POP

// ---------------------------------------------------------
static apError ap_threadpool_createWorkerThread(apWorkerThread *worker,
                                                apUInt8 tid) {
    // create the worker thread
    (void)snprintf(worker->name, 32, "worker-%d", tid);  // FIXME: doc me
    worker->thread =
        SDL_CreateThread(ap_threadpool_fn, worker->name, (void *)worker);

    // check if the thread was created
    if (worker->thread == NULL) {
        AP_RETURN_ERR(AP_ERR_PAL_THREAD_INIT,
                      "failed to create worker thread: %s", SDL_GetError());
    }

    return AP_OK;  // success
}

// ---------------------------------------------------------
apError ap_threadpool_init(apUInt8 num_workers, apQueue *job_queue) {
    apError err;

    // check if the number of workers exceeds the maximum allowed
    if (num_workers > AP_THREAD_MAX_WORKERS) {
        AP_RETURN_ERR(AP_ERR_PAL_THREAD_INIT,
                      "number of workers exceeds maximum allowed: max is %d",
                      AP_THREAD_MAX_WORKERS);
    }

    // FIXME: doc me
    g_threadpool_num_workers = num_workers;

    // initialize the worker pool
    for (apUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        apWorkerThread *worker = NULL;
        err = ap_mem_malloc(g_pal_malloc, (void **)&worker,
                            sizeof(apWorkerThread));
        if (err != AP_OK) {
            return err;
        }

        g_worker_pool[i] = worker;
    }

    // establish the job queue
    g_threadpool_job_queue = job_queue;

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_threadpool_start(void) {
    apError err;

    // create the worker threads
    for (apUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        // get the worker threads to run
        err = ap_threadpool_createWorkerThread(g_worker_pool[i], i);
        if (err != AP_OK) {
            return err;
        }
    }

    // set the active flag
    g_threadpool_isActive = true;

    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_threadpool_hasHalted(void) { return !ap_threadpool_isActive(); }

// ---------------------------------------------------------
void ap_threadpool_halt(void) { ap_threadpool_setActive(false); }

// ---------------------------------------------------------
apError ap_threadpool_shutDown(void) {
    // set the active flag to false
    // FIXME: crit section here
    ap_threadpool_setActive(false);

    // free the worker pool
    for (apUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        if (g_worker_pool[i] != NULL) {
            // wait for the worker thread to finish
            SDL_WaitThread(g_worker_pool[i]->thread, NULL);

            // free the worker thread
            ap_mem_free(g_pal_malloc, g_worker_pool[i]);

            // set the worker thread pointer to NULL
            g_worker_pool[i] = NULL;
        }
    }

    // update the number of workers
    g_threadpool_num_workers = 0;

    return AP_OK;
}

// ---------------------------------------------------------
void ap_threadpool_waitForWorkers(void) {
    // wait for all worker threads to finish
    for (apUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        if (g_worker_pool[i]->thread != NULL) {
            SDL_WaitThread(g_worker_pool[i]->thread, NULL);
        }
    }
}
