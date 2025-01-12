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

#ifndef SN_PAL_THREAD_H
#define SN_PAL_THREAD_H

// clang-format off
#include "aperture/error.h"
#include "aperture/prereqs.h"
// clang-format on

// FIXME: implement me when the time comes
// typedef struct apSpinLock apSpinLock;
// typedef struct apAtomicInt apAtomicInt;

/**
 * @struct snThreadInitParams
 * @brief Structure to hold initialization parameters for thread creation.
 *
 * This structure contains the parameters required to initialize and create
 * worker threads in a thread pool.
 */
typedef struct snThreadInitParams {
    snUInt8 num_workers;        // number of worker threads
    snMemoryAllocator *malloc;  // thread pool memory allocator
} snThreadInitParams;

/**
 * @typedef snMutex
 * @brief A type definition for a mutex structure used in the aperture library.
 */
typedef struct snMutex snMutex;

/**
 * @brief Creates a new mutex.
 *
 * This function initializes a new mutex and assigns it to the provided pointer.
 *
 * @param[out] mutex A pointer to a pointer that will be set to the newly
 * created mutex.
 * @return Returns an error code of type snError indicating the success or
 * failure of the operation.
 */
snError sn_thread_mutexNew(snMutex **mutex);

/**
 * @brief Frees the resources associated with the specified mutex.
 *
 * This function releases any resources that were allocated for the given
 * mutex. After calling this function, the mutex should not be used again.
 *
 * @param mutex A pointer to the mutex to be freed.
 */
void sn_thread_mutexFree(snMutex *mutex);

/**
 * @brief Locks the specified mutex.
 *
 * This function locks the given mutex to ensure that only one thread can access
 * the critical section of code protected by this mutex at a time. If the mutex
 * is already locked by another thread, the calling thread will block until the
 * mutex becomes available.
 *
 * @param mutex A pointer to the mutex to be locked.
 */
void sn_thread_mutexLock(snMutex *mutex);

/**
 * @brief Unlocks the specified mutex.
 *
 * This function releases the lock held by the specified mutex, allowing other
 * threads to acquire the lock.
 *
 * @param mutex A pointer to the mutex to be unlocked.
 */
void sn_thread_mutexUnlock(snMutex *mutex);

/**
 * @brief Initializes the thread pool subsystem with the specified parameters.
 *
 * This function sets up a thread pool based on the initialization parameters
 * provided in the `snThreadInitParams` structure. It prepares the necessary
 * resources and threads to handle concurrent tasks.
 *
 * @param params A pointer to an `snThreadInitParams` structure containing
 *               the initialization parameters for the thread pool.
 *
 * @return Returns an `snError` code indicating the success or failure of the
 *         initialization process.
 */
snError sn_threadpool_init(snThreadInitParams *params);

/**
 * @brief Checks if the worker thread pool has halted.
 *
 * This function returns a boolean value indicating whether the worker
 * thread pool has halted, namely, whether the worker thread pool is
 * currently active and processing jobs from the internal job queue.
 *
 * @return snBool True if the worker thread pool has halted, false otherwise.
 */
snBool sn_threadpool_hasHalted(void);

/**
 * @brief Halts the entire worker thread pool.
 *
 * This function stops the execution of all threads in the worker thread pool.
 * It is typically used to pause or terminate the operation of the entire pool.
 * The exact behavior may depend on the underlying platform and implementation.
 */
void sn_threadpool_halt(void);

/**
 * @brief Starts all worker threads.
 *
 * This function is responsible for initiating the worker pool,
 * allowing them to start plucking and processing jobs from the internal job
 * queue.
 *
 * @return Returns an error code of type `snError` indicating the success or
 * failure of the thread start operation.
 */
snError sn_threadpool_start(void);

/**
 * @brief Waits for all worker threads to complete their tasks.
 *
 * This function blocks the calling thread until all worker threads have
 * been halted (see: sn_threadpool_halt). It ensures that all parallel
 * operations are completed before proceeding. This function will get rid
 * of the worker threads but it will not free the worker pool, as it is done by
 * sn_threadpool_shutDown.
 */
void sn_threadpool_join(void);

/**
 * @brief Shuts down the worker thread subsystem.
 *
 * This function stops all worker threads from processing any more jobs and
 * waits for them to finish their current tasks. It then frees the worker pool
 * and sets the number of workers to zero.
 */
void sn_threadpool_shutDown(void);

#endif  // SN_PAL_THREAD_H
