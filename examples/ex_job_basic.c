/*
 * ex_job_basic.c
 * ---------------
 * Basic usage of the job and thread subsystems
 */

#include <stdio.h>

#include "aperture/error.h"
#include "aperture/log.h"
#include "aperture/pal/pal.h"

void f_job1(apJobContext *ctx) {
    const char *msg = (const char *)ctx->data;
    printf("hello world from job1: job id is %d: data contains message: %s\n",
           ctx->job_id, msg);
}

void f_job2(apJobContext *ctx) {
    const char *msg = (const char *)ctx->data;
    printf("hello world from job2: job id is %d: data contains message: %s\n",
           ctx->job_id, msg);
    printf("I'll wait for a bit and then I'll stop the entire job machine\n");
    for (int i = 0; i < 100; i++) {
        printf("job: %d, I'm still waiting ... %d\n", ctx->job_id, i);
    }

    // this will give the signal to the job system to stop
    // all worker threads from processing any more jobs
    // until this is called the job system will keep running
    // ap_job_join() will wait for all worker threads to finish
    ap_job_halt();
}

int main(void) {
    apError err;

    // initialize the job system
    err = ap_pal_init(NULL);  // use the default memory allocator
    err = ap_job_init(2);

    // schedule two jobs
    err = ap_job_schedule(&f_job1, "should I fail?");
    err = ap_job_schedule(&f_job2, "I hope not!");

    // wait for all worker threads to finish
    ap_job_join();

    // shut down the job system
    err = ap_job_shutDown();

    // shut down the PAL system
    err = ap_pal_shutDown();

    if (err != AP_OK) {
        AP_LOG_ERROR("%s", ap_err_getLastError());
    }

    return 0;
}
