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

#include <stdio.h>

// clang-format off
#include "SDL3/SDL_mutex.h"
#include "aperture/error.h"
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal_job.h"
#include "aperture/pal/pal_thread.h"
#include "aperture/types.h"
#include "pal_internal.h"
// clang-format on

#define AP_THREAD_WORKER_NAME_MAX_LEN 32  // max length of a worker thread name
#define AP_THREAD_MAX_WORKERS 32          // maximum number of worker threads

/**
 * @struct apMutex
 * @brief A structure that encapsulates an SDL_Mutex.
 *
 * This structure is used to represent a mutex in the application.
 * It contains a single member, which is a pointer to an SDL_Mutex.
 *
 * @var apMutex::mutex
 * A pointer to an SDL_Mutex that is used for mutual exclusion.
 */
typedef struct apMutex {
    SDL_Mutex *mutex;
} apMutex;

/**
 * @typedef apWorkerThread
 * @brief A structure representing a worker thread in the Aperture library.
 */
typedef struct apWorkerThread {
    SDL_Thread *thread;                        // thread implementation
    SDL_ThreadID thread_id;                    // thread id
    apUInt64 id;                               // worker id
    char name[AP_THREAD_WORKER_NAME_MAX_LEN];  // thread name
} apWorkerThread;

// worker pool
static apWorkerThread *g_worker_pool[AP_THREAD_MAX_WORKERS] = {0};

static apUInt8 g_threadpool_num_workers = 0;           // number of workers
static apMemoryAllocator *g_threadpool_malloc = NULL;  // PAL memory allocator

// FIXME: make me an atomic, perhaps?
static apBool g_threadpool_isActive = false;         // active flag
static apMutex *g_threadpool_isActive_mutex = NULL;  // active flag mutex

// ---------------------------------------------------------
apError ap_thread_mutexNew(apMutex **mutex) {
    apError err;
    apMutex *new_mutex = NULL;

    // allocate memory for the mutex
    err = ap_mem_malloc(g_threadpool_malloc, (void **)&new_mutex,
                        sizeof(apMutex));
    if (err != AP_OK) {
        return err;
    }

    // create the mutex
    new_mutex->mutex = SDL_CreateMutex();
    if (new_mutex->mutex == NULL) {
        ap_mem_free(g_threadpool_malloc, new_mutex);
        AP_RETURN_ERR(AP_ERR_PAL_THREAD_MUTEX_INIT,
                      "failed to create mutex: %s", SDL_GetError());
    }

    // set the mutex
    *mutex = new_mutex;

    return AP_OK;
}

// ---------------------------------------------------------
void ap_thread_mutexFree(apMutex *mutex) {
    if (mutex) {
        // destroy the mutex
        SDL_DestroyMutex(mutex->mutex);

        // free the mutex
        ap_mem_free(g_threadpool_malloc, mutex);
    }
}

// ---------------------------------------------------------
void ap_thread_mutexLock(apMutex *mutex) {
    if (mutex) {
        SDL_LockMutex(mutex->mutex);
    }
}

// ---------------------------------------------------------
void ap_thread_mutexUnlock(apMutex *mutex) { SDL_UnlockMutex(mutex->mutex); }

// ---------------------------------------------------------
static apBool inline ap_threadpool_isActive(void) {
    apBool isActive;

    // lock the active flag mutex
    ap_thread_mutexLock(g_threadpool_isActive_mutex);

    // read the active flag
    isActive = g_threadpool_isActive;

    // unlock the active flag mutex
    ap_thread_mutexUnlock(g_threadpool_isActive_mutex);

    return isActive;
}

// ---------------------------------------------------------
static void inline ap_threadpool_setActive(apBool active) {
    // lock the active flag mutex
    ap_thread_mutexLock(g_threadpool_isActive_mutex);

    // set the active flag
    g_threadpool_isActive = active;

    // unlock the active flag mutex
    ap_thread_mutexUnlock(g_threadpool_isActive_mutex);
}

APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-parameter")
// NOLINTBEGIN(misc-unused-parameters)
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
static int ap_threadpool_fn(void *data) {
    apJob *new_job = NULL;  // new job to be executed
    apJobContext job_ctx;   // context to be passed to the job function

    // get the worker thread itself
    apWorkerThread *this_worker =
        (apWorkerThread *)data;  // workers are self-aware

    // worker loop
    while (ap_threadpool_isActive()) {
        // get a job from the queue
        new_job = ap_job_dequeue();

        if (new_job) {
            AP_LOG_DEBUG(
                "worker_id=%s: job_id=%d: job_name=%s: executing job ...",
                this_worker->name, new_job->id, new_job->name);

            // set the job context and data
            job_ctx.job_id = new_job->id;
            job_ctx.job_name = new_job->name;
            job_ctx.data = new_job->data;

            // execute the job
            new_job->func(&job_ctx);

            // FIXME: crit section here
            // free the job
            ap_job_destroy(new_job);
        }
    }

    AP_LOG_DEBUG("%s: worker thread finished", this_worker->name);
    return 0;
}
// NOLINTEND(misc-unused-parameters)
APERTURE_CLANG_SUPPRESS_WARNING_POP

// ---------------------------------------------------------
static inline apError ap_threadpool_createWorkerThread(apWorkerThread *worker,
                                                       apUInt8 worker_id) {
    // create the worker thread
    (void)snprintf(worker->name, 32, "worker-%d", worker_id);
    worker->thread =
        SDL_CreateThread(ap_threadpool_fn, worker->name, (void *)worker);

    // check if the thread was created
    if (worker->thread == NULL) {
        AP_RETURN_ERR(AP_ERR_PAL_THREAD_INIT,
                      "failed to create worker thread: %s", SDL_GetError());
    }

    // get the thread id
    worker->thread_id = SDL_GetThreadID(worker->thread);

    // set the worker id
    worker->id = worker_id;

    AP_LOG_DEBUG("%s: SDL_ThreadID(%llu): worker thread created", worker->name,
                 worker->thread_id);
    return AP_OK;  // success
}

// ---------------------------------------------------------
apError ap_threadpool_init(apThreadInitParams *params) {
    apError err;

    // FIXME: consider assert
    // check if the number of workers exceeds the maximum allowed
    if (params->num_workers > AP_THREAD_MAX_WORKERS) {
        AP_RETURN_ERR(AP_ERR_PAL_THREAD_INIT,
                      "number of workers exceeds maximum allowed: max is %d",
                      AP_THREAD_MAX_WORKERS);
    }

    // FIXME: consider assert
    // set the memory allocator
    if (!params->malloc) {
        AP_RETURN_ERR(AP_ERR_PAL_THREAD_INIT,
                      "valid memory allocator not provided");
    }
    g_threadpool_malloc = params->malloc;

    // Set up the number of workers
    g_threadpool_num_workers = params->num_workers;

    // initialize the worker pool
    AP_LOG_DEBUG("initializing worker thread pool with %d workers",
                 g_threadpool_num_workers);
    for (apUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        apWorkerThread *worker = NULL;
        err = ap_mem_malloc(g_threadpool_malloc, (void **)&worker,
                            sizeof(apWorkerThread));
        if (err != AP_OK) {
            return err;
        }

        g_worker_pool[i] = worker;
    }

    // create the active flag mutex
    ap_thread_mutexNew(&g_threadpool_isActive_mutex);

    AP_LOG_DEBUG("worker thread pool initialized");
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_threadpool_start(void) {
    apError err;

    AP_LOG_DEBUG("starting worker thread(s) ...");

    // set the active flag
    // This needs to be done immediately before the worker threads are started
    ap_threadpool_setActive(true);

    // create the worker threads
    for (apUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        // get the worker threads to run
        err = ap_threadpool_createWorkerThread(g_worker_pool[i], i);
        if (err != AP_OK) {
            // set the active flag to false
            ap_threadpool_setActive(false);

            // return the error
            return err;
        }
    }

    AP_LOG_DEBUG("worker thread(s) started and waiting for jobs ...");
    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_threadpool_hasHalted(void) { return !ap_threadpool_isActive(); }

// ---------------------------------------------------------
void ap_threadpool_halt(void) {
    AP_LOG_WARN("worker thread pool has been halted!");
    ap_threadpool_setActive(false);
}

// ---------------------------------------------------------
apError ap_threadpool_shutDown(void) {
    AP_LOG_DEBUG("shutting down worker thread pool");

    // free the worker pool
    for (apUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        if (g_worker_pool[i] != NULL) {
            if (g_worker_pool[i]->thread != NULL) {
                // wait for the worker thread to finish
                SDL_WaitThread(g_worker_pool[i]->thread, NULL);
            }

            // free the worker thread
            ap_mem_free(g_threadpool_malloc, g_worker_pool[i]);

            // set the worker thread pointer to NULL
            g_worker_pool[i] = NULL;
        }
    }

    // update the number of workers
    g_threadpool_num_workers = 0;

    // set the active flag to false
    ap_threadpool_setActive(false);

    // free the active flag mutex
    ap_thread_mutexFree(g_threadpool_isActive_mutex);

    return AP_OK;
}

// ---------------------------------------------------------
void ap_threadpool_join(void) {
    AP_LOG_DEBUG("waiting for worker thread(s) to finish ...");

    // wait for all worker threads to finish
    for (apUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        if (g_worker_pool[i]->thread != NULL) {
            // Wait for the worker thread to finish
            // This will block and will clean up the thread
            SDL_WaitThread(g_worker_pool[i]->thread, NULL);

            // set the thread pointer to NULL
            // so that ap_threadpool_shutDown() does not
            // attempt to free it again
            g_worker_pool[i]->thread = NULL;
        }
    }

    AP_LOG_DEBUG("worker thread(s) have finished");
}
