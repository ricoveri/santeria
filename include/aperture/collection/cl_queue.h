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
 * @brief Destroys the specified queue and deallocates its memory.
 *
 * This function destroys the queue pointed to by `queue` and deallocates any
 * memory associated with it using the provided memory allocator.
 *
 * @param queue A pointer to the queue to be destroyed.
 * @param allocator A pointer to the memory allocator to be used for
 * deallocating the queue's memory.
 * @return An error code of type `apError` indicating the success or failure of
 *         the operation.
 */
apError ap_cl_queueDestroy(apQueue* queue, apMemoryAllocator* allocator);

/**
 * @brief Enqueues an item into the specified queue.
 *
 * This function adds an item to the end of the queue. The memory for the item
 * is allocated using the provided memory allocator.
 *
 * @param queue A pointer to the queue where the item will be enqueued.
 * @param item A pointer to the item to be enqueued.
 * @param allocator A pointer to the memory allocator to be used for allocating
 *                  memory for the item.
 * @return An error code of type apError indicating the success or failure of
 *         the operation.
 */
apError ap_cl_queueEnqueue(apQueue* queue, void* item,
                           apMemoryAllocator* allocator);

// dequeue an item
apError ap_cl_queueDequeue(apQueue* queue, void** item,
                           apMemoryAllocator* allocator);

// get the size of the queue
apUInt16 ap_cl_queueSize(apQueue* queue);

// check if the queue is empty
apBool ap_cl_queueIsEmpty(apQueue* queue);

#endif  // AP_CL_QUEUE_H
