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
 * cl_queue.c
 * ---------------
 * Standard Queue implementation
 */

// clang-format off
#include "santeria/memory/memory.h"
#include "santeria/collection/cl_queue.h"
// clang-format on

// ---------------------------------------------------------
typedef struct apQueueNode {
    void* data;
    struct apQueueNode* previous;  // pointer to the previous node
} apQueueNode;

// ---------------------------------------------------------
typedef struct snQueue {
    apQueueNode *front, *rear;  // pointers to the front and rear nodes
    snUInt16 size;              // size of the queue
    snMemoryAllocator* malloc;  // memory allocator
} snQueue;

// ---------------------------------------------------------
snError ap_cl_queueNew(snQueue** queue, snMemoryAllocator* allocator) {
    snQueue* new_queue;  // new queue

    // check for NULL pointers
    SN_ASSERT(queue != NULL);
    SN_ASSERT(allocator != NULL);

    // bootstrap the queue by using its own allocator
    sn_mem_malloc(allocator, (void**)&new_queue, sizeof(snQueue));

    // check for allocation errors
    if (new_queue == NULL) {
        *queue = NULL;
        SN_RETURN_ERR(SN_ERR_CL_QUEUE_NEW,
                      "CL: Failed to allocate memory for the queue");
    }

    // zero out the memory
    // this will set all pointers to NULL
    // also sets the size to 0
    SN_MEM_ZERO(new_queue, sizeof(snQueue));

    // assign the allocator
    new_queue->malloc = allocator;

    // assign the new queue to the pointer
    *queue = new_queue;

    // return results
    return SN_OK;
}

// ---------------------------------------------------------
void ap_cl_queueDestroy(snQueue* queue) {
    // check for NULL pointers
    SN_ASSERT(queue != NULL);

    // free all nodes
    while (queue->front != NULL) {
        apQueueNode* temp = queue->front;
        queue->front = queue->front->previous;
        SN_MEM_FREE(queue->malloc, temp);
    }

    // free the queue
    snMemoryAllocator* tmp = queue->malloc;
    SN_MEM_FREE(tmp, queue);
}

// ---------------------------------------------------------
snUInt16 ap_cl_queueSize(snQueue* queue) {
    // check for NULL pointers
    SN_ASSERT(queue != NULL);

    return queue->size;
}

// ---------------------------------------------------------
snBool ap_cl_queueIsEmpty(snQueue* queue) {
    // check for NULL pointers
    SN_ASSERT(queue != NULL);

    return queue->size == 0;
}

// ---------------------------------------------------------
snError ap_cl_queueEnqueue(snQueue* queue, void* item) {
    apQueueNode* new_node;

    // check for NULL pointers
    SN_ASSERT(queue != NULL);

    // create a new node
    sn_mem_malloc(queue->malloc, (void**)&new_node, sizeof(apQueueNode));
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

    return SN_OK;
}

// ---------------------------------------------------------
snError ap_cl_queueDequeue(snQueue* queue, void** item) {
    apQueueNode* temp;

    // check for NULL pointers
    SN_ASSERT(queue != NULL);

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
        SN_MEM_FREE(queue->malloc, temp);

        // decrement the size
        queue->size--;
    }

    return SN_OK;
}
