// FIXME: doc me

// clang-format off
#include "aperture/pal/pal_job.h"
#include "aperture/error.h"
#include "pal_internal.h"
// clang-format on

static apQueue *g_job_queue;   // job queue
static apBool g_init = false;  // job subsystem initialization flag

// ---------------------------------------------------------
apError ap_job_init(apUInt8 num_workers) {
    apError err;
    // verify PAL was initialized
    err = ap_pal_wasInit();
    if (err != AP_OK) {
        return err;
    }

    // create the job queue
    err = ap_cl_queueNew(&g_job_queue, g_pal_malloc);
    if (err != AP_OK) {
        return err;
    }

    // initialize the worker thread subsystem
    err = ap_thread_init(num_workers, g_job_queue);
    if (err != AP_OK) {
        return err;
    }

    // success
    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_job_wasInit(void) { return g_init; }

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
    if (!g_init) {
        AP_RETURN_ERR(AP_ERR_PAL_JOB_INIT, "job subsystem not initialized");
    }

    // shut down the worker thread subsystem
    err = ap_thread_shutDown();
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
    if (!g_init) {
        AP_RETURN_ERR(AP_ERR_PAL_JOB_INIT, "job subsystem not initialized");
    }

    // verify the worker thread subsystem is pumping jobs from the job queue
    if (!ap_thread_isActive()) {
        AP_LOG_DEBUG("job subsystem not active, starting worker threads ...");
        // FIXME: what if this fails?
        ap_thread_start();  // FIXME: maybe a better name?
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
void ap_job_join(void) {
    // FIXME: implement me
    // FIXME: cheap busy wait
    // while (ap_cl_queueSize(g_job_queue) > 0) {
    // FIXME: consider a sleep here
    // SSE2 _mm_pause(); ?
    // }
    // fIXME: implement me
    ap_thread_waitForWorkers();
}

// ---------------------------------------------------------
void ap_job_stop(void) { ap_thread_stop(); }
