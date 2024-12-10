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
 * cl_queue.c
 * ---------------
 * Standard Queue implementation
 */

// clang-format off
#include "aperture/collection/cl_queue.h"
#include "aperture/pal/pal_thread.h"
// clang-format on

// ---------------------------------------------------------
typedef struct apQueueNode {
    void* data;
    struct apQueueNode* previous;  // pointer to the previous node
} apQueueNode;

// ---------------------------------------------------------
// FIXME: implement allocator as part of the queue
typedef struct apQueue {
    apQueueNode *front, *rear;  // pointers to the front and rear nodes
    apUInt16 size;              // size of the queue
    apMutex* mutex;             // mutex
} apQueue;

// ---------------------------------------------------------
apError ap_cl_queueNew(apQueue** queue, apMemoryAllocator* allocator) {
    apQueue* new_queue;  // new queue

    // FIXME: overhead, consider asserts
    // check for NULL pointers
    if (queue == NULL) {
        AP_RETURN_ERR(AP_ERR_CL_QUEUE_NEW,
                      "CL: Attempted to create a queue with a NULL pointer");
    }

    // allocate memory for the new queue
    ap_mem_malloc(allocator, (void**)&new_queue, sizeof(apQueue));

    // check for allocation errors
    if (new_queue == NULL) {
        *queue = NULL;
        AP_RETURN_ERR(AP_ERR_CL_QUEUE_NEW,
                      "CL: Failed to allocate memory for the queue");
    }

    // zero out the memory
    // this will set all pointers to NULL
    // also sets the size to 0
    AP_MEM_ZERO(new_queue, apQueue);

    // create the access mutex
    ap_thread_mutexNew(&new_queue->mutex);

    // assign the new queue to the pointer
    *queue = new_queue;

    // return results
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_cl_queueDestroy(apQueue* queue, apMemoryAllocator* allocator) {
    // FIXME: overhead, consider asserts
    // check for NULL pointers
    if (queue == NULL) {
        AP_RETURN_ERR(AP_ERR_CL_QUEUE_DESTROY,
                      "CL: Attempted to destroy a NULL queue");
    }

    // free all nodes
    while (queue->front != NULL) {
        apQueueNode* temp = queue->front;
        queue->front = queue->front->previous;
        ap_mem_free(allocator, temp);
    }

    // free the mutex
    ap_thread_mutexFree(queue->mutex);

    // free the queue
    ap_mem_free(allocator, queue);

    // return results
    return AP_OK;
}

// ---------------------------------------------------------
apUInt16 ap_cl_queueSize(apQueue* queue) {
    // check for NULL pointers
    if (queue == NULL) {
        return 0;
    }

    return queue->size;
}

// ---------------------------------------------------------
apBool ap_cl_queueIsEmpty(apQueue* queue) {
    // check for NULL pointers
    if (queue == NULL) {
        return true;
    }

    return queue->size == 0;
}

// ---------------------------------------------------------
apError ap_cl_queueEnqueue(apQueue* queue, void* item,
                           apMemoryAllocator* allocator) {
    apQueueNode* new_node;

    // FIXME: overhead, consider asserts
    // check for NULL pointers
    if (queue == NULL) {
        AP_RETURN_ERR(AP_ERR_CL_QUEUE_ENQUEUE,
                      "CL: Attempted to enqueue an item to a NULL queue");
    }

    // lock the mutex
    ap_thread_mutexLock(queue->mutex);

    // create a new node
    ap_mem_malloc(allocator, (void**)&new_node, sizeof(apQueueNode));
    new_node->data = item;
    new_node->previous = NULL;

    if (queue->rear == NULL) {
        // the queue is empty at this point
        queue->front = queue->rear = new_node;
    } else {
        // add the new node to the rear
        queue->rear->previous = new_node;
        queue->rear = new_node;
    }

    // increment the size
    queue->size++;

    // unlock the mutex
    ap_thread_mutexUnlock(queue->mutex);

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_cl_queueDequeue(apQueue* queue, void** item,
                           apMemoryAllocator* allocator) {
    apQueueNode* temp;

    // FIXME: overhead, consider asserts
    // check for NULL pointers
    if (queue == NULL) {
        AP_RETURN_ERR(AP_ERR_CL_QUEUE_DEQUEUE,
                      "CL: Attempted to dequeue an item from a NULL queue");
    }

    // lock the mutex
    ap_thread_mutexLock(queue->mutex);

    // check if the queue is empty
    if (queue->front == NULL) {
        *item = NULL;
    } else {
        // assign the item to the pointer
        *item = queue->front->data;

        // remove the front node
        temp = queue->front;
        queue->front = queue->front->previous;

        // check if the queue is empty
        if (queue->front == NULL) {
            queue->rear = NULL;
        }

        // free the node
        ap_mem_free(allocator, temp);

        // decrement the size
        queue->size--;
    }

    // lock the mutex
    ap_thread_mutexUnlock(queue->mutex);

    return AP_OK;
}
