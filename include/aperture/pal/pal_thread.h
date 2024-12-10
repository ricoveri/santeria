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
 * WARNING: HERE BE DRAGONS
 * -------------------------
 * This API is mostly for the benefit of the job subsystem and must not be used
 * directly. Use the job subsystem API instead (see: aperture/pal/pal_job.h)
 */

/*
 * pal_thread.h
 * ---------------
 * PAL: Threads subsystem
 */

#ifndef AP_PAL_THREAD_H
#define AP_PAL_THREAD_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/collection/collection.h"
// clang-format on

/**
 * @brief Initializes a thread pool with a specified number of worker threads.
 *
 * This function sets up a thread pool with the given number of worker threads
 * and associates it with the provided job queue. The thread pool will manage
 * the execution of jobs from the queue.
 *
 * @param num_workers The number of worker threads to create in the thread pool.
 * @param job_queue A pointer to the job queue that the thread pool will use to
 *                  retrieve jobs for execution.
 *
 * @return An error code indicating the success or failure of the
 * initialization.
 */
apError ap_threadpool_init(apUInt8 num_workers, apQueue *job_queue,
                           apMemoryAllocator *threadpool_malloc);

/**
 * @brief Checks if the worker thread pool has halted.
 *
 * This function returns a boolean value indicating whether the worker
 * thread pool has halted, namely, whether the worker thread pool is
 * currently active and processing jobs from the internal job queue.
 *
 * @return apBool True if the worker thread pool has halted, false otherwise.
 */
apBool ap_threadpool_hasHalted(void);

/**
 * @brief Halts the entire worker thread pool.
 *
 * This function stops the execution of all threads in the worker thread pool.
 * It is typically used to pause or terminate the operation of the entire pool.
 * The exact behavior may depend on the underlying platform and implementation.
 */
void ap_threadpool_halt();

/**
 * @brief Starts all worker threads.
 *
 * This function is responsible for initiating the worker pool,
 * allowing them to start plucking and processing jobs from the internal job
 * queue.
 *
 * @return Returns an error code of type `apError` indicating the success or
 * failure of the thread start operation.
 */
apError ap_threadpool_start(void);

/**
 * @brief Waits for all worker threads to complete their tasks.
 *
 * This function blocks the calling thread until all worker threads have
 * been halted (see: ap_threadpool_halt). It ensures that all parallel
 * operations are completed before proceeding. This function will get rid
 * of the worker threads but it will not free the worker pool, as it is done by
 * ap_threadpool_shutDown.
 */
void ap_threadpool_join(void);

/**
 * @brief Shuts down the worker thread subsystem.
 *
 * This function stops all worker threads from processing any more jobs and
 * waits for them to finish their current tasks. It then frees the worker pool
 * and sets the number of workers to zero.
 *
 * @return An error code indicating the success or failure of the shutdown
 * operation.
 */
apError ap_threadpool_shutDown(void);

#endif  // AP_PAL_THREAD_H
