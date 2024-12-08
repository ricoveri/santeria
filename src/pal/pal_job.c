// FIXME: doc me

// clang-format off
#include "aperture/pal/pal_job.h"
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

    // create the job queue
    err = ap_cl_queueNew(&g_job_queue, g_pal_malloc);
    if (err != AP_OK) {
        return err;
    }

    // initialize the worker thread subsystem
    err = ap_threadpool_init(num_workers, g_job_queue);
    if (err != AP_OK) {
        return err;
    }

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

    // dequeue and delete all pending jobs
    while (true) {
        ap_cl_queueDequeue(g_job_queue, (void **)&job, g_pal_malloc);
        if (job) {
            // free the job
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

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_job_shutDown(void) {
    apError err;

    // verify job subsystem was initialized
    if (!g_job_init) {
        AP_RETURN_ERR(AP_ERR_PAL_JOB_INIT, "job subsystem not initialized");
    }

    // shut down the worker thread subsystem
    err = ap_threadpool_shutDown();
    if (err != AP_OK) {
        return err;
    }

    // destroy the job queue
    ap_job_purgeJobQueue();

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
        // FIXME: what if this fails?
        ap_threadpool_start();  // FIXME: maybe a better name?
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
void ap_job_join(void) { ap_threadpool_waitForWorkers(); }

// ---------------------------------------------------------
void ap_job_halt(void) { ap_threadpool_halt(); }
