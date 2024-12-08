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
static apUInt8 g_thread_num_workers = 0;
static apQueue *g_thread_job_queue;  // job queue
static apBool g_thread_isActive = false;

// ---------------------------------------------------------
static apBool inline ap_thread_isActive(void) { return g_thread_isActive; }

// ---------------------------------------------------------
static void inline ap_thread_setActive(apBool active) {
    g_thread_isActive = active;
}

APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-parameter")
// static void th_workerThread(void) {
// NOLINTNEXTLINE(misc-unused-parameters)
static int ap_thread_fn(void *data) {
    // FIXME: doc me
    apJob *job;
    apJobContext job_ctx;

    // worker loop
    // FIXME: infinite loop at the moment
    // FIXME: crit section here
    while (ap_thread_isActive()) {
        // get a job from the queue
        // FIXME: crit section here
        ap_cl_queueDequeue(g_thread_job_queue, (void **)&job, g_pal_malloc);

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
static apError th_createWorkerThread(apWorkerThread *worker, apUInt8 tid) {
    // create the worker thread
    (void)snprintf(worker->name, 32, "worker-%d", tid);  // FIXME: doc me
    worker->thread =
        SDL_CreateThread(ap_thread_fn, worker->name, (void *)worker);

    // check if the thread was created
    if (worker->thread == NULL) {
        AP_RETURN_ERR(AP_ERR_PAL_THREAD_INIT,
                      "failed to create worker thread: %s", SDL_GetError());
    }

    return AP_OK;  // success
}

// ---------------------------------------------------------
apError ap_thread_init(apUInt8 num_workers, apQueue *job_queue) {
    apError err;

    // check if the number of workers exceeds the maximum allowed
    if (num_workers > AP_THREAD_MAX_WORKERS) {
        AP_RETURN_ERR(AP_ERR_PAL_THREAD_INIT,
                      "number of workers exceeds maximum allowed: max is %d",
                      AP_THREAD_MAX_WORKERS);
    }

    // FIXME: doc me
    g_thread_num_workers = num_workers;

    // initialize the worker pool
    for (apUInt8 i = 0; i < g_thread_num_workers; i++) {
        apWorkerThread *worker = NULL;
        err = ap_mem_malloc(g_pal_malloc, (void **)&worker,
                            sizeof(apWorkerThread));
        if (err != AP_OK) {
            return err;
        }

        g_worker_pool[i] = worker;
    }

    // establish the job queue
    g_thread_job_queue = job_queue;

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_thread_start(void) {
    apError err;

    // create the worker threads
    for (apUInt8 i = 0; i < g_thread_num_workers; i++) {
        // get the worker threads to run
        err = th_createWorkerThread(g_worker_pool[i], i);
        if (err != AP_OK) {
            return err;
        }
    }

    // set the active flag
    g_thread_isActive = true;

    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_thread_hasHalted(void) { return !ap_thread_isActive(); }

// ---------------------------------------------------------
void ap_thread_halt(void) { ap_thread_setActive(false); }

// ---------------------------------------------------------
apError ap_thread_shutDown(void) {
    // set the active flag to false
    // FIXME: crit section here
    ap_thread_setActive(false);

    // free the worker pool
    for (apUInt8 i = 0; i < g_thread_num_workers; i++) {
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
    g_thread_num_workers = 0;

    return AP_OK;
}

// ---------------------------------------------------------
void ap_thread_waitForWorkers(void) {
    // wait for all worker threads to finish
    for (apUInt8 i = 0; i < g_thread_num_workers; i++) {
        if (g_worker_pool[i]->thread != NULL) {
            SDL_WaitThread(g_worker_pool[i]->thread, NULL);
        }
    }
}
