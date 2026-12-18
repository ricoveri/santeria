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
 * pal_thread.c
 * ---------------
 * PAL: Thread pool subsystem
 */

#include <SDL3/SDL.h>
#include <stdio.h>

// clang-format off
#include "santeria/error.h"
#include "santeria/limits.h"
#include "santeria/log.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_job.h"
#include "santeria/pal/pal_thread.h"
// clang-format on

/**
 * @struct snMutex
 * @brief A structure that encapsulates an SDL_Mutex.
 *
 * This structure is used to represent a mutex in the application.
 * It contains a single member, which is a pointer to an SDL_Mutex.
 *
 * @var snMutex::mutex
 * A pointer to an SDL_Mutex that is used for mutual exclusion.
 */
typedef struct snMutex {
    SDL_Mutex *mutex;
} snMutex;

// snAtomicInt is a value type that is used through SDL_AtomicInt, so the two
// must have the same layout
SN_STATIC_ASSERT(sizeof(snAtomicInt) == sizeof(SDL_AtomicInt),
                 "snAtomicInt must match SDL_AtomicInt in size");
SN_STATIC_ASSERT(offsetof(snAtomicInt, value) == offsetof(SDL_AtomicInt, value),
                 "snAtomicInt must match SDL_AtomicInt in layout");

/**
 * @struct snCondition
 * @brief A structure that encapsulates an SDL_Condition.
 */
typedef struct snCondition {
    SDL_Condition *condition;
} snCondition;

/**
 * @typedef apWorkerThread
 * @brief A structure representing a worker thread in the Santería library.
 */
typedef struct {
    SDL_Thread *thread;                        // thread implementation
    SDL_ThreadID thread_id;                    // thread id
    snUInt64 id;                               // worker id
    char name[SN_THREAD_WORKER_NAME_MAX_LEN];  // thread name
} snWorkerThread;

// worker pool
static snWorkerThread *g_worker_pool[SN_THREAD_MAX_WORKERS] = {0};

static snUInt8 g_threadpool_num_workers = 0;           // number of workers
static snMemoryAllocator *g_threadpool_malloc = NULL;  // PAL memory allocator

static snAtomicInt g_threadpool_isActive;          // active flag (0 = halted)
static snCondition *g_threadpool_workCond = NULL;  // workers sleep here

// ---------------------------------------------------------
snInt32 sn_thread_atomicIntGet(snAtomicInt *atomic) {
    SN_ASSERT(atomic != NULL);

    return SDL_GetAtomicInt((SDL_AtomicInt *)atomic);
}

// ---------------------------------------------------------
snInt32 sn_thread_atomicIntSet(snAtomicInt *atomic, snInt32 value) {
    SN_ASSERT(atomic != NULL);

    return SDL_SetAtomicInt((SDL_AtomicInt *)atomic, value);
}

// ---------------------------------------------------------
snInt32 sn_thread_atomicIntAdd(snAtomicInt *atomic, snInt32 delta) {
    SN_ASSERT(atomic != NULL);

    return SDL_AddAtomicInt((SDL_AtomicInt *)atomic, delta);
}

// ---------------------------------------------------------
snError sn_thread_mutexNew(snMutex **mutex) {
    snError err;
    snMutex *new_mutex = NULL;

    // sanity checks
    SN_ASSERT(mutex != NULL);
    SN_ASSERT(g_threadpool_malloc != NULL);

    // allocate memory for the mutex
    err = sn_mem_malloc(g_threadpool_malloc, (void **)&new_mutex,
                        sizeof(snMutex));
    if (err != SN_OK) {
        return err;
    }

    // create the mutex
    new_mutex->mutex = SDL_CreateMutex();
    if (new_mutex->mutex == NULL) {
        SN_MEM_FREE(g_threadpool_malloc, new_mutex);
        SN_RETURN_ERR(SN_ERR_PAL_THREAD_MUTEX_INIT,
                      "failed to create mutex: %s", SDL_GetError());
    }

    // set the mutex
    *mutex = new_mutex;

    return SN_OK;
}

// ---------------------------------------------------------
void sn_thread_mutexFree(snMutex *mutex) {
    if (!mutex || !mutex->mutex) {
        SN_LOG_DEBUG("thread: mutex is NULL, nothing to free");
        return;
    }

    // sanity checks
    SN_ASSERT(g_threadpool_malloc != NULL);

    // destroy the mutex
    SDL_DestroyMutex(mutex->mutex);

    // free the mutex
    SN_MEM_FREE(g_threadpool_malloc, mutex);
}

// ---------------------------------------------------------
void sn_thread_mutexLock(snMutex *mutex) {
    // sanity checks
    SN_ASSERT(mutex != NULL);

    SDL_LockMutex(mutex->mutex);
}

// ---------------------------------------------------------
void sn_thread_mutexUnlock(snMutex *mutex) { SDL_UnlockMutex(mutex->mutex); }

// ---------------------------------------------------------
snError sn_thread_conditionNew(snCondition **condition) {
    snError err;
    snCondition *new_cond = NULL;

    // sanity checks
    SN_ASSERT(condition != NULL);
    SN_ASSERT(g_threadpool_malloc != NULL);

    // allocate memory for the condition
    err = sn_mem_malloc(g_threadpool_malloc, (void **)&new_cond,
                        sizeof(snCondition));
    if (err != SN_OK) {
        return err;
    }

    // create the condition
    new_cond->condition = SDL_CreateCondition();
    if (new_cond->condition == NULL) {
        SN_MEM_FREE(g_threadpool_malloc, new_cond);
        SN_RETURN_ERR(SN_ERR_PAL_THREAD_COND_INIT,
                      "failed to create condition: %s", SDL_GetError());
    }

    *condition = new_cond;

    return SN_OK;
}

// ---------------------------------------------------------
void sn_thread_conditionFree(snCondition *condition) {
    if (!condition || !condition->condition) {
        SN_LOG_DEBUG("thread: condition is NULL, nothing to free");
        return;
    }

    // sanity checks
    SN_ASSERT(g_threadpool_malloc != NULL);

    SDL_DestroyCondition(condition->condition);
    SN_MEM_FREE(g_threadpool_malloc, condition);
}

// ---------------------------------------------------------
void sn_thread_conditionWait(snCondition *condition, snMutex *mutex) {
    // sanity checks
    SN_ASSERT(condition != NULL);
    SN_ASSERT(mutex != NULL);

    SDL_WaitCondition(condition->condition, mutex->mutex);
}

// ---------------------------------------------------------
void sn_thread_conditionSignal(snCondition *condition) {
    SN_ASSERT(condition != NULL);

    SDL_SignalCondition(condition->condition);
}

// ---------------------------------------------------------
void sn_thread_conditionBroadcast(snCondition *condition) {
    SN_ASSERT(condition != NULL);

    SDL_BroadcastCondition(condition->condition);
}

SANTERIA_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-parameter")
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
static int sn_threadpool_worker_fn(void *data) {
    snJob *new_job = NULL;  // new job to be executed
    snJobContext job_ctx;   // context to be passed to the job function

    // sanity checks
    SN_ASSERT(data != NULL);

    // get the worker thread itself
    SANTERIA_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-variable")
    snWorkerThread *this_worker =
        (snWorkerThread *)data;  // workers are self-aware
    SANTERIA_CLANG_SUPPRESS_WARNING_POP

    // worker loop
    while (sn_thread_atomicIntGet(&g_threadpool_isActive) != 0) {
        // get a job from the queue (sleeps while the queue is empty)
        new_job = sn_job_dequeue();

        if (new_job) {
            SN_LOG_DEBUG(
                "worker_id=%s: job_id=%d: job_name=%s: executing job ...",
                this_worker->name, new_job->id, new_job->name);

            // set the job context and data
            job_ctx.job_id = new_job->id;
            job_ctx.job_name = new_job->name;
            job_ctx.data = new_job->data;

            // execute the job
            new_job->func(&job_ctx);

            // free the job
            sn_job_destroy(new_job);
        }
    }

    SN_LOG_DEBUG("%s: worker thread finished", this_worker->name);
    return 0;
}
// NOLINTEND(misc-unused-parameters)
SANTERIA_CLANG_SUPPRESS_WARNING_POP

// ---------------------------------------------------------
static inline snError sn_threadpool_createWorkerThread(snWorkerThread *worker,
                                                       snUInt8 worker_id) {
    // sanity checks
    SN_ASSERT(worker != NULL);
    SN_ASSERT(g_threadpool_num_workers > 0);
    SN_ASSERT(g_threadpool_malloc != NULL);
    SN_ASSERT(sn_pal_wasInit());

    // create the worker thread
    (void)snprintf(worker->name, 32, "worker-%d", worker_id);
    worker->thread =
        SDL_CreateThread(sn_threadpool_worker_fn, worker->name, (void *)worker);

    // check if the thread was created
    if (worker->thread == NULL) {
        SN_RETURN_ERR(SN_ERR_PAL_THREAD_INIT,
                      "failed to create worker thread: %s", SDL_GetError());
    }

    // get the thread id
    worker->thread_id = SDL_GetThreadID(worker->thread);

    // set the worker id
    worker->id = worker_id;

#ifdef SANTERIA_PLATFORM_WINDOWS
#define SN_SDL_THREAD_LOG_FMT "%s: SDL_ThreadID(%llu): worker thread created"
#else
#define SN_SDL_THREAD_LOG_FMT "%s: SDL_ThreadID(%lu): worker thread created"
#endif
    SN_LOG_DEBUG(SN_SDL_THREAD_LOG_FMT, worker->name, worker->thread_id);
    return SN_OK;  // success
}

// ---------------------------------------------------------
// Clears the active flag and wakes every worker sleeping for work
static void sn_threadpool_stop(void) {
    sn_thread_atomicIntSet(&g_threadpool_isActive, 0);
    if (g_threadpool_workCond != NULL) {
        sn_thread_conditionBroadcast(g_threadpool_workCond);
    }
}

// ---------------------------------------------------------
snError sn_threadpool_init(snThreadInitParams *params) {
    snError err;

    // sanity checks
    SN_ASSERT(params != NULL);
    SN_ASSERT(params->malloc != NULL);
    SN_ASSERT(params->num_workers > 0);
    SN_ASSERT(sn_pal_wasInit());

    // check if the number of workers exceeds the maximum allowed
    if (params->num_workers > SN_THREAD_MAX_WORKERS) {
        SN_RETURN_ERR(SN_ERR_PAL_THREAD_INIT,
                      "number of workers exceeds maximum allowed: max is %d",
                      SN_THREAD_MAX_WORKERS);
    }

    // set the memory allocator
    g_threadpool_malloc = params->malloc;

    // Set up the number of workers
    g_threadpool_num_workers = params->num_workers;

    // create the condition workers sleep on while there is no work
    err = sn_thread_conditionNew(&g_threadpool_workCond);
    if (err != SN_OK) {
        return err;
    }

    // initialize the worker pool
    SN_LOG_DEBUG("initializing worker thread pool with %d workers",
                 g_threadpool_num_workers);
    for (snUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        snWorkerThread *worker = NULL;
        err = sn_mem_malloc(g_threadpool_malloc, (void **)&worker,
                            sizeof(snWorkerThread));
        SN_MEM_ZERO(worker, sizeof(snWorkerThread));
        if (err != SN_OK) {
            return err;
        }

        g_worker_pool[i] = worker;
    }

    SN_LOG_DEBUG("worker thread pool initialized");
    return SN_OK;
}

// ---------------------------------------------------------
snError sn_threadpool_start(void) {
    snError err;

    // sanity checks
    SN_ASSERT(g_threadpool_num_workers > 0);
    SN_ASSERT(g_threadpool_malloc != NULL);
    SN_ASSERT(sn_pal_wasInit());

    SN_LOG_DEBUG("starting worker thread(s) ...");

    // set the active flag
    sn_thread_atomicIntSet(&g_threadpool_isActive, 1);

    // create the worker threads
    for (snUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        // get the worker threads to run
        err = sn_threadpool_createWorkerThread(g_worker_pool[i], i);
        if (err != SN_OK) {
            // set the active flag to false and wake any started worker
            sn_threadpool_stop();

            // return the error
            return err;
        }
    }

    SN_LOG_DEBUG("worker thread(s) started and waiting for jobs ...");
    return SN_OK;
}

// ---------------------------------------------------------
snBool sn_threadpool_hasHalted(void) {
    return sn_thread_atomicIntGet(&g_threadpool_isActive) == 0;
}

// ---------------------------------------------------------
void sn_threadpool_halt(void) {
    SN_LOG_WARN("worker thread pool has been halted!");
    sn_threadpool_stop();
}

// ---------------------------------------------------------
void sn_threadpool_waitForWork(snMutex *queueMutex) {
    // sanity checks
    SN_ASSERT(queueMutex != NULL);
    SN_ASSERT(g_threadpool_workCond != NULL);

    sn_thread_conditionWait(g_threadpool_workCond, queueMutex);
}

// ---------------------------------------------------------
void sn_threadpool_notifyWork(void) {
    // sanity checks
    SN_ASSERT(g_threadpool_workCond != NULL);

    sn_thread_conditionSignal(g_threadpool_workCond);
}

// ---------------------------------------------------------
void sn_threadpool_shutDown(void) {
    SN_LOG_DEBUG("shutting down worker thread pool");

    // fallback for callers that did not halt the pool: without this the wait
    // below would block forever on workers that never exit. The job system
    // (sn_job_shutDown) has already halted and joined under the queue mutex,
    // which is the race-free way.
    sn_threadpool_stop();

    // free the worker pool
    for (snUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        if (g_worker_pool[i] != NULL) {
            if (g_worker_pool[i]->thread != NULL) {
                // wait for the worker thread to finish
                SDL_WaitThread(g_worker_pool[i]->thread, NULL);
            }

            // free the worker thread
            SN_MEM_FREE(g_threadpool_malloc, g_worker_pool[i]);
        }

        // set the worker thread pointer to NULL
        g_worker_pool[i] = NULL;
    }

    // reset all global variables
    // --------------------------------

    // free the work condition (all workers have been waited on)
    sn_thread_conditionFree(g_threadpool_workCond);
    g_threadpool_workCond = NULL;

    g_threadpool_num_workers = 0;  // reset the number of workers
    sn_thread_atomicIntSet(&g_threadpool_isActive, 0);  // reset active flag
    g_threadpool_malloc = NULL;  // reset the memory allocator

    // zero out the worker pool (just in case)
    SN_MEM_ZERO(g_worker_pool, sizeof(g_worker_pool));
}

// ---------------------------------------------------------
void sn_threadpool_join(void) {
    // sanity checks
    SN_ASSERT(g_threadpool_num_workers > 0);
    SN_ASSERT(g_threadpool_malloc != NULL);
    SN_ASSERT(sn_pal_wasInit());

    SN_LOG_DEBUG("waiting for worker thread(s) to finish ...");

    // wait for all worker threads to finish
    for (snUInt8 i = 0; i < g_threadpool_num_workers; i++) {
        if (g_worker_pool[i]->thread != NULL) {
            // Wait for the worker thread to finish
            // This will block and will clean up the thread
            SDL_WaitThread(g_worker_pool[i]->thread, NULL);

            // set the thread pointer to NULL
            // so that sn_threadpool_shutDown() does not
            // attempt to free it again
            g_worker_pool[i]->thread = NULL;
        }
    }

    SN_LOG_DEBUG("worker thread(s) have finished");
}
