// FIXME: doc me

// clang-format off
#include "aperture/error.h"
#include "aperture/pal/pal_job.h"
#include "aperture/pal/pal_core.h"
#include "aperture/types.h"
#include "pal_internal.h"
// clang-format on

struct apWorkerThread {
    apUInt8 id;
};

static apWorkerThread *g_worker_pool = NULL;
static apUInt8 g_num_workers = 0;
static apQueue *g_job_queue;  // job queue
static apBool g_isActive = false;

// ---------------------------------------------------------
apError ap_thread_init(apUInt8 num_workers, apQueue *job_queue) {
    apError err;

    // initialize the worker pool
    err = ap_mem_malloc(g_malloc, (void **)&g_worker_pool,
                        sizeof(apWorkerThread) * num_workers);
    if (err != AP_OK) {
        AP_RETURN_ERR(AP_ERR_PAL_JOB_INIT, "failed to allocate worker pool");
    }

    // FIXME: doc me
    g_num_workers = num_workers;

    // establish the job queue
    g_job_queue = job_queue;

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_thread_start(void) {
    // get the worker threads to run
    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_thread_isActive(void) { return g_isActive; }

// ---------------------------------------------------------
apError ap_thread_shutDown(void) { return AP_OK; }
