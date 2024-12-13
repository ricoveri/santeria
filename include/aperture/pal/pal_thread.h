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
#include "aperture/error.h"
#include "aperture/prereqs.h"
#include "aperture/collection/collection.h"
// clang-format on

// FIXME: implement me when the time comes
// typedef struct apSpinLock apSpinLock;
// typedef struct apAtomicInt apAtomicInt;

/**
 * @struct apThreadInitParams
 * @brief Structure to hold initialization parameters for thread creation.
 *
 * This structure contains the parameters required to initialize and create
 * worker threads in a thread pool.
 *
 * @var apThreadInitParams::num_workers
 * Number of worker threads to be created.
 *
 * @var apThreadInitParams::threadpool_malloc
 * Pointer to a memory allocator for the thread pool.
 */
typedef struct apThreadInitParams {
    apUInt8 num_workers;        // number of worker threads
    apMemoryAllocator *malloc;  // thread pool memory allocator
} apThreadInitParams;

/**
 * @typedef apMutex
 * @brief A type definition for a mutex structure used in the aperture library.
 */
typedef struct apMutex apMutex;

/**
 * @brief Creates a new mutex.
 *
 * This function initializes a new mutex and assigns it to the provided pointer.
 *
 * @param[out] mutex A pointer to a pointer that will be set to the newly
 * created mutex.
 * @return Returns an error code of type apError indicating the success or
 * failure of the operation.
 */
apError ap_thread_mutexNew(apMutex **mutex);

/**
 * @brief Frees the resources associated with the specified mutex.
 *
 * This function releases any resources that were allocated for the given
 * mutex. After calling this function, the mutex should not be used again.
 *
 * @param mutex A pointer to the mutex to be freed.
 */
void ap_thread_mutexFree(apMutex *mutex);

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
void ap_thread_mutexLock(apMutex *mutex);

/**
 * @brief Unlocks the specified mutex.
 *
 * This function releases the lock held by the specified mutex, allowing other
 * threads to acquire the lock.
 *
 * @param mutex A pointer to the mutex to be unlocked.
 */
void ap_thread_mutexUnlock(apMutex *mutex);

/**
 * @brief Initializes the thread pool subsystem with the specified parameters.
 *
 * This function sets up a thread pool based on the initialization parameters
 * provided in the `apThreadInitParams` structure. It prepares the necessary
 * resources and threads to handle concurrent tasks.
 *
 * @param params A pointer to an `apThreadInitParams` structure containing
 *               the initialization parameters for the thread pool.
 *
 * @return Returns an `apError` code indicating the success or failure of the
 *         initialization process.
 */
apError ap_threadpool_init(apThreadInitParams *params);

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
