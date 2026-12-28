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
 * pal_job.h
 * ---------------
 * PAL: Job subsystem
 */

#ifndef SN_PAL_JOB_H
#define SN_PAL_JOB_H

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
#include "santeria/limits.h"

#include <stddef.h>
// clang-format on

// Forward declarations
struct snJobContext;
struct snJob;

/**
 * @typedef snJobFunc
 * @brief A function pointer type for job functions.
 *
 * This type defines a function pointer for job functions that take a pointer
 * to an snJobContext structure as an argument.
 *
 * @param snJobContext* A pointer to the job context structure.
 */
typedef void (*snJobFunc)(struct snJobContext*);

/**
 * @typedef snJobID
 * @brief A type definition for job identifiers.
 *
 * This type is used to represent job IDs
 * It is defined as an unsigned 16-bit integer (snUInt16).
 */
typedef snUInt16 snJobID;

/**
 * @brief Structure representing a job
 */
typedef struct snJob {
    snJobID id;                      // job id
    char name[SN_JOB_NAME_MAX_LEN];  // job name
    snJobFunc func;                  // job function
    void* data;                      // data to be passed to the job function
} snJob;

/**
 * @brief Structure representing the context of a job.
 * It includes the job id associated with it and a pointer to the data
 * that the job function will use.
 */
typedef struct snJobContext {
    snJobID job_id;  // job id
    char* job_name;  // job name
    void* data;      // data to be passed to the job function (see: snJobFunc)
} snJobContext;

/**
 * @struct snJobScheduleParams
 * @brief Structure to hold parameters for job scheduling.
 */
typedef struct snJobScheduleParams {
    snJobFunc func;  // job function
    snJobID id;      // job id
    char* name;      // job name
    void* data;      // data to be passed to the job function
} snJobScheduleParams;

/**
 * @struct snJobInitParams
 * @brief Structure to hold initialization parameters for job system.
 *
 * This structure contains the necessary parameters to initialize the job
 * system, including the number of worker threads and memory allocators for jobs
 * and thread pool.
 *
 */
typedef struct snJobInitParams {
    snUInt8 num_workers;                   // number of worker threads
    snMemoryAllocator* job_malloc;         // job memory allocator
    snMemoryAllocator* threadpool_malloc;  // thread pool memory allocator
} snJobInitParams;

/**
 * @brief Initializes the job subsystem with the given parameters.
 *
 * @param params A pointer to an snJobInitParams structure containing the
 * initialization parameters.
 * @return An snError indicating the success or failure of the initialization.
 */
snError sn_job_init(snJobInitParams* params);

/**
 * @brief Checks if the job system was initialized.
 *
 * This function returns a boolean value indicating whether the job system
 * has been initialized.
 *
 * @return snBool True if the job system was initialized, false otherwise.
 */
snBool sn_job_wasInit(void);

/**
 * @brief Schedules a job with the given parameters.
 *
 * @param params A pointer to an snJobScheduleParams structure containing
 *               the parameters for the job to be scheduled.
 *
 * @return An snError code indicating the success or failure of the operation.
 */
snError sn_job_schedule(snJobScheduleParams* params);

/**
 * @brief Destroys the specified job.
 *
 * This function releases any resources associated with the given job.
 *
 * @param job A pointer to the job to be destroyed.
 */
void sn_job_destroy(snJob* job);

/**
 * @brief Dequeues a job from the job queue, sleeping while it is empty.
 *
 * Blocks the calling worker until a job is available or the worker thread
 * pool is halted (see sn_job_halt). Meant to be called by workers only.
 *
 * @return A pointer to the dequeued job, or NULL if the pool was halted.
 */
snJob* sn_job_dequeue(void);

/**
 * @brief Waits for all jobs to complete.
 *
 * This function blocks the calling thread until all jobs have finished
 * executing and the job system has been halted (see: sn_job_halt).
 */
void sn_job_join(void);

/**
 * @brief Waits until every job with one of the given IDs has finished.
 *
 * Returns when no job with any of the IDs is queued or running. IDs are not
 * unique, so this covers every job that shares an ID. An ID that was never
 * scheduled counts as finished, so schedule before waiting.
 *
 * A job cannot wait for other jobs. Do not call sn_job_shutDown() while a
 * thread is waiting.
 *
 * @param count Number of IDs that follow. It must match: the compiler cannot
 * check it.
 * @param ... The snJobID values, for example `sn_job_waitFor(3, 1, 2, 7)`.
 * @return SN_OK when they have finished; SN_ERR_PAL_JOB_WAIT if one is still
 * queued and the pool is halted or not started, so it would never run;
 * SN_ERR_PAL_JOB_WAIT_IN_JOB when called from a job.
 */
snError sn_job_waitFor(size_t count, ...);

/**
 * @brief Halts the entire job system.
 *
 * This function halts the entire job system, preventing any further jobs to be
 * executed by the worker threads. Consequently, all worker threads will be
 * stopped from processing any more jobs.
 */
void sn_job_halt(void);

/**
 * @brief Shuts down the job system.
 *
 * This function shuts down the job system, stopping all worker threads
 * from processing any more jobs and freeing all resources associated with
 * the job system.
 */
void sn_job_shutDown(void);

/**
 * @brief This function kicks off the execution of all scheduled jobs,
 * and it will do so until sn_job_halt() is called.
 *
 * @return snError Returns an error code indicating the success or failure of
 * the job start operation.
 */
snError sn_job_start(void);

#endif  // SN_PAL_JOB_H
