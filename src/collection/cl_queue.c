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
#include "aperture/memory/memory.h"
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
    apMemoryAllocator* malloc;  // memory allocator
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

    // FIXME: assert allocator is not NULL

    // bootstrap the queue by using its own allocator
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

    // assign the allocator
    new_queue->malloc = allocator;

    // assign the new queue to the pointer
    *queue = new_queue;

    // return results
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_cl_queueDestroy(apQueue* queue) {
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
        ap_mem_free(queue->malloc, temp);
    }

    // free the queue
    apMemoryAllocator* tmp = queue->malloc;
    ap_mem_free(tmp, queue);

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
apError ap_cl_queueEnqueue(apQueue* queue, void* item) {
    apQueueNode* new_node;

    // FIXME: overhead, consider asserts
    // check for NULL pointers
    if (queue == NULL) {
        AP_RETURN_ERR(AP_ERR_CL_QUEUE_ENQUEUE,
                      "CL: Attempted to enqueue an item to a NULL queue");
    }

    // create a new node
    ap_mem_malloc(queue->malloc, (void**)&new_node, sizeof(apQueueNode));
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

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_cl_queueDequeue(apQueue* queue, void** item) {
    apQueueNode* temp;

    // FIXME: overhead, consider asserts
    // check for NULL pointers
    if (queue == NULL) {
        AP_RETURN_ERR(AP_ERR_CL_QUEUE_DEQUEUE,
                      "CL: Attempted to dequeue an item from a NULL queue");
    }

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
        ap_mem_free(queue->malloc, temp);

        // decrement the size
        queue->size--;
    }

    return AP_OK;
}
