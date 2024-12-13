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
 * cl_queue.h
 * ---------------
 * Standard queue implementation
 */

#ifndef AP_CL_QUEUE_H
#define AP_CL_QUEUE_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/types.h"
#include "aperture/memory/memory.h"
// clang-format on

/**
 * @typedef apQueue
 * @brief A type definition for the apQueue structure.
 */
typedef struct apQueue apQueue;

/**
 * @brief Creates a new queue.
 *
 * This function initializes a new queue and assigns it to the provided pointer.
 *
 * @param[out] queue Pointer to the queue to be created.
 * @param[in] allocator Memory allocator to be used for the queue.
 *
 * @return Returns an error code of type apError indicating the success or
 * failure of the operation.
 */
apError ap_cl_queueNew(apQueue** queue, apMemoryAllocator* allocator);

/**
 * @brief Destroys the specified queue and releases any associated resources.
 *
 * This function deallocates the memory and resources associated with the given
 * queue. After calling this function, the queue pointer should not be used
 * unless it is reinitialized.
 *
 * @param queue A pointer to the queue to be destroyed.
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_cl_queueDestroy(apQueue* queue);

/**
 * @brief Enqueues an item into the specified queue.
 *
 * This function adds an item to the end of the queue. The memory for the item
 * is allocated using the provided memory allocator.
 *
 * @param queue A pointer to the queue where the item will be enqueued.
 * @param item A pointer to the item to be enqueued.
 * @return An error code of type apError indicating the success or failure of
 *         the operation.
 */
apError ap_cl_queueEnqueue(apQueue* queue, void* item);

/**
 * @brief Dequeues an item from the specified queue.
 *
 * This function removes an item from the front of the queue and returns it.
 *
 * @param queue A pointer to the queue from which the item will be dequeued.
 * @param item A pointer to a location where the dequeued item will be stored.
 *             The caller is responsible for ensuring that this pointer is
 * valid.
 *
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_cl_queueDequeue(apQueue* queue, void** item);

/**
 * @brief Returns the number of elements in the queue.
 *
 * This function retrieves the current size of the specified queue.
 *
 * @param queue A pointer to the queue whose size is to be determined.
 * @return The number of elements in the queue.
 */
apUInt16 ap_cl_queueSize(apQueue* queue);

/**
 * @brief Checks if the queue is empty.
 *
 * This function determines whether the specified queue is empty.
 *
 * @param queue A pointer to the queue to be checked.
 * @return Returns `true` if the queue is empty, otherwise returns `false`.
 */
apBool ap_cl_queueIsEmpty(apQueue* queue);

#endif  // AP_CL_QUEUE_H
