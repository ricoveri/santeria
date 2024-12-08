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
 * @brief Structure representing a job
 */
typedef struct apJob {
    apUInt8 id;      // job id
    apJobFunc func;  // job function
    void *data;      // data to be passed to the job function
} apJob;

/**
 * @brief Structure representing the context of a job.
 * It includes the job id associated with it and a pointer to the data
 * that the job function will use.
 */
typedef struct apJobContext {
    apUInt8 job_id;  // job id
    void *data;      // data to be passed to the job function (see: apJobFunc)
} apJobContext;

/**
 * @brief Initializes the job system with the specified number of workers.
 *
 * This function sets up the job system to manage and distribute tasks among
 * the specified number of worker threads.
 *
 * @param num_workers The number of worker threads to initialize.
 *                    Must be a positive integer.
 * @return Returns an error code of type apError indicating the success or
 *         failure of the initialization process.
 */
apError ap_job_init(apUInt8 num_workers);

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
 * @brief Schedules a job to be executed.
 *
 * This function schedules a job to be executed with the provided contextual
 * data.
 *
 * @param func The job function to be executed.
 * @param data A pointer to the data to be passed to the job function.
 * @return An error code of type apError indicating the success or failure of
 * the scheduling operation.
 */
apError ap_job_schedule(apJobFunc func, void *data);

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
 *
 * @return An error code of type apError indicating the success or failure of
 * the shutdown operation.
 */
apError ap_job_shutDown(void);

#endif  // AP_PAL_JOB_H
