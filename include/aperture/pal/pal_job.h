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
 * pal_job.h
 * ---------------
 * PAL: Job subsystem
 */

#ifndef AP_PAL_JOB_H
#define AP_PAL_JOB_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/collection/collection.h"
#include "aperture/error.h"
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal_core.h"
#include "aperture/types.h"
// clang-format on

#define AP_JOB_NAME_MAX_LEN 32  // job name size

// Forward declarations
struct apJobContext;
struct apJob;

/**
 * @typedef apJobFunc
 * @brief A function pointer type for job functions.
 *
 * This type defines a function pointer for job functions that take a pointer
 * to an apJobContext structure as an argument.
 *
 * @param apJobContext* A pointer to the job context structure.
 */
typedef void (*apJobFunc)(struct apJobContext *);

/**
 * @typedef apJobID
 * @brief A type definition for job identifiers.
 *
 * This type is used to represent job IDs within the aperture system.
 * It is defined as an unsigned 16-bit integer (apUInt16).
 */
typedef apUInt16 apJobID;

/**
 * @brief Structure representing a job
 */
typedef struct apJob {
    apJobID id;                      // job id
    char name[AP_JOB_NAME_MAX_LEN];  // job name
    apJobFunc func;                  // job function
    void *data;                      // data to be passed to the job function
} apJob;

/**
 * @brief Structure representing the context of a job.
 * It includes the job id associated with it and a pointer to the data
 * that the job function will use.
 */
typedef struct apJobContext {
    apJobID job_id;  // job id
    char *job_name;  // job name
    void *data;      // data to be passed to the job function (see: apJobFunc)
} apJobContext;

/**
 * @struct apJobScheduleParams
 * @brief Structure to hold parameters for job scheduling.
 */
typedef struct apJobScheduleParams {
    apJobFunc func;  // job function
    apJobID id;      // job id
    char *name;      // job name
    void *data;      // data to be passed to the job function
} apJobScheduleParams;

/**
 * @struct apJobInitParams
 * @brief Structure to hold initialization parameters for job system.
 *
 * This structure contains the necessary parameters to initialize the job
 * system, including the number of worker threads and memory allocators for jobs
 * and thread pool.
 *
 * @var apJobInitParams::num_workers
 * Number of worker threads to be created.
 *
 * @var apJobInitParams::job_malloc
 * Pointer to the memory allocator for job allocations.
 *
 * @var apJobInitParams::threadpool_malloc
 * Pointer to the memory allocator for thread pool allocations.
 */
typedef struct apJobInitParams {
    apUInt8 num_workers;                   // number of worker threads
    apMemoryAllocator *job_malloc;         // job memory allocator
    apMemoryAllocator *threadpool_malloc;  // thread pool memory allocator
} apJobInitParams;

/**
 * @brief Initializes the job subsystem with the given parameters.
 *
 * @param params A pointer to an apJobInitParams structure containing the
 * initialization parameters.
 * @return An apError indicating the success or failure of the initialization.
 */
apError ap_job_init(apJobInitParams *params);

/**
 * @brief Checks if the job system was initialized.
 *
 * This function returns a boolean value indicating whether the job system
 * has been initialized.
 *
 * @return apBool True if the job system was initialized, false otherwise.
 */
apBool ap_job_wasInit(void);

/**
 * @brief Schedules a job with the given parameters.
 *
 * @param params A pointer to an apJobScheduleParams structure containing
 *               the parameters for the job to be scheduled.
 *
 * @return An apError code indicating the success or failure of the operation.
 */
apError ap_job_schedule(apJobScheduleParams *params);

/**
 * @brief Destroys the specified job.
 *
 * This function releases any resources associated with the given job.
 *
 * @param job A pointer to the job to be destroyed.
 */
void ap_job_destroy(apJob *job);

/**
 * @brief Dequeues a job from the job queue.
 *
 * This function removes and returns a job from the front of the job queue.
 *
 * @return A pointer to the dequeued job, or NULL if the queue is empty.
 */
apJob *ap_job_dequeue(void);

/**
 * @brief Waits for all jobs to complete.
 *
 * This function blocks the calling thread until all jobs have finished
 * executing and the job system has been halted (see: ap_job_halt).
 */
void ap_job_join(void);

/**
 * @brief Halts the entire job system.
 *
 * This function halts the entire job system, preventing any further jobs to be
 * executed by the worker threads. Consequently, all worker threads will be
 * stopped from processing any more jobs.
 */
void ap_job_halt(void);

/**
 * @brief Shuts down the job system.
 *
 * This function shuts down the job system, stopping all worker threads
 * from processing any more jobs and freeing all resources associated with
 * the job system.
 */
void ap_job_shutDown(void);

/**
 * @brief This function kicks off the execution of all scheduled jobs,
 * and it will do so until ap_job_halt() is called.
 *
 * @return apError Returns an error code indicating the success or failure of
 * the job start operation.
 */
apError ap_job_start(void);

#endif  // AP_PAL_JOB_H
