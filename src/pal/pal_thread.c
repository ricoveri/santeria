// FIXME: doc me
#include <stdio.h>

// clang-format off
#include "SDL3/SDL_thread.h"
#include "aperture/pal/pal_job.h"
#include "pal_internal.h"
// clang-format on

struct apWorkerThread {
    SDL_Thread *thread;
    char name[32];
};

static apWorkerThread *g_worker_pool = NULL;
static apUInt8 g_num_workers = 0;
static apQueue *g_job_queue;  // job queue
static apBool g_isActive = false;

/**
 * @brief Worker thread function.
 *
 * This function is executed by a worker thread. It performs the tasks
 * assigned to the thread.
 *
 * @param data Pointer to the data passed to the thread function.
 * @return An integer indicating the status of the thread execution.
 */
APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-parameter")
// NOLINTNEXTLINE(misc-unused-parameters)
static int th_workerThread(void *data) {
    // FIXME: doc me
    apJob *job;
    apJobContext job_ctx;

    // worker loop
    // FIXME: infinite loop at the moment
    while (true) {
        // get a job from the queue
        ap_cl_queueDequeue(g_job_queue, (void **)&job, g_pal_malloc);

        if (job) {
            // set the job context
            job_ctx.job_id = job->id;
            job_ctx.data = job->data;

            // execute the job
            job->func(&job_ctx);

            // free the job
            // FIXME: what if the job is NULL?
            // FIXME: what if it fails to deallocate the job?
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
        // SDL_CreateThread(th_workerThread, worker->name, (void *)worker);
        SDL_CreateThread(th_workerThread, "FIXME", (void *)NULL);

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

    // initialize the worker pool
    err = ap_mem_malloc(g_pal_malloc, (void **)&g_worker_pool,
                        sizeof(apWorkerThread) * num_workers);
    if (err != AP_OK) {
        AP_RETURN_ERR(AP_ERR_PAL_THREAD_INIT, "failed to allocate worker pool");
    }

    // FIXME: doc me
    g_num_workers = num_workers;

    // establish the job queue
    g_job_queue = job_queue;

    return AP_OK;
}

// ---------------------------------------------------------
// CONTINUEHERE
apError ap_thread_start(void) {
    apError err;

    // create the worker threads
    for (apUInt8 i = 0; i < g_num_workers; i++) {
        // get the worker threads to run
        err = th_createWorkerThread(&g_worker_pool[i], i);
        if (err != AP_OK) {
            return err;
        }
    }

    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_thread_isActive(void) { return g_isActive; }

// ---------------------------------------------------------
apError ap_thread_shutDown(void) {
    // reset job queue
    g_job_queue = NULL;

    // free the worker pool
    if (g_worker_pool != NULL) {
        ap_mem_free(g_pal_malloc, g_worker_pool);
        g_worker_pool = NULL;
    }

    // reset the number of workers
    g_num_workers = 0;

    return AP_OK;
}

// ---------------------------------------------------------
void ap_thread_waitForWorkers(void) {
    // wait for all worker threads to finish
    if (g_worker_pool != NULL) {
        for (apUInt8 i = 0; i < g_num_workers; i++) {
            if (g_worker_pool[i].thread != NULL) {
                SDL_WaitThread(g_worker_pool[i].thread, NULL);
            }
        }
    }
}
