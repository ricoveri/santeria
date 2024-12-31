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
 * cl_list.c
 * ---------------
 * Standard doubly linked list implementation
 */

// clang-format off
#include "aperture/memory/memory.h"
#include "aperture/collection/cl_list.h"
// clang-format on

/**
 * @struct apListNode
 * @brief A node in a doubly linked list.
 *
 * This structure represents a node in a doubly linked list, where each node
 * contains a pointer to the data it holds, as well as pointers to the previous
 * and next nodes in the list.
 *
 * @var apListNode::data
 * Pointer to the data held by this node.
 *
 * @var apListNode::previous
 * Pointer to the previous node in the list.
 *
 * @var apListNode::next
 * Pointer to the next node in the list.
 */
typedef struct apListNode {
    void* data;
    struct apListNode* previous;
    struct apListNode* next;
} apListNode;

/**
 * @struct apList
 * @brief A structure representing a doubly linked list.
 *
 * This structure defines a doubly linked list with pointers to the head and
 * tail nodes, the size of the list, and a memory allocator for dynamic memory
 * management.
 *
 * @var apList::head
 * Pointer to the first node in the list.
 *
 * @var apList::tail
 * Pointer to the last node in the list.
 *
 * @var apList::size
 * The number of nodes in the list.
 *
 * @var apList::malloc
 * Pointer to a memory allocator used for dynamic memory management.
 */
typedef struct apList {
    apListNode* head;
    apListNode* tail;
    apUInt16 size;
    apMemoryAllocator* malloc;
} apList;

/**
 * @struct apListIterator
 * @brief Iterator for traversing an apList.
 *
 * This structure is used to iterate over the elements of an apList.
 *
 * @var apListIterator::list
 * Pointer to the apList being iterated.
 *
 * @var apListIterator::node
 * Pointer to the current node in the apList.
 */
typedef struct apListIterator {
    apList* list;
    apListNode* node;
} apListIterator;

// ---------------------------------------------------------
apError ap_cl_listNew(apList** list, apMemoryAllocator* allocator) {
    apList* new_list;

    // check for NULL pointers
    AP_ASSERT(list != NULL);
    AP_ASSERT(allocator != NULL);

    // bootstrap the list by using its own allocator
    ap_mem_malloc(allocator, (void**)&new_list, sizeof(apList));

    // check for allocation errors
    if (new_list == NULL) {
        *list = NULL;
        AP_RETURN_ERR(AP_ERR_CL_LIST_NEW,
                      "CL: Failed to allocate memory for the list");
    }

    // zero out the memory
    // this will set all pointers to NULL
    // also sets the size to 0
    AP_MEM_ZERO(new_list, sizeof(apList));

    // assign the allocator
    new_list->malloc = allocator;

    // assign the new list to the pointer
    *list = new_list;

    // return results
    return AP_OK;
}

// ---------------------------------------------------------
void ap_cl_listDestroy(apList* list) {
    apListNode* current = list->head;
    apListNode* next;

    // check for NULL pointers
    AP_ASSERT(list != NULL);

    // free all nodes
    while (current != NULL) {
        next = current->next;
        AP_MEM_FREE(list->malloc, current);
        current = next;
    }

    // free the list
    AP_MEM_FREE(list->malloc, list);
}

// ---------------------------------------------------------
apError ap_cl_listInsert(apList* list, void* item) {
    apListNode* new_node;

    // check for NULL pointers
    AP_ASSERT(list != NULL);
    AP_ASSERT(item != NULL);

    // allocate memory for the new node
    apError err =
        ap_mem_malloc(list->malloc, (void**)&new_node, sizeof(apListNode));

    // check for allocation errors
    if (err != AP_OK) {
        AP_RETURN_ERR(AP_ERR_CL_LIST_INSERT,
                      "CL: Failed to allocate memory for the new node");
    }

    // zero out the memory
    // this will set all pointers to NULL
    AP_MEM_ZERO(new_node, sizeof(apListNode));

    // assign the data to the new node
    new_node->data = item;

    // check if the list is empty
    if (list->size == 0) {
        list->head = new_node;
        list->tail = new_node;
    } else {
        // insert the new node at the head
        new_node->next = list->head;
        list->head->previous = new_node;
        list->head = new_node;
    }

    // increment the size of the list
    list->size++;

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_cl_listRemove(apList* list, void* item) {
    // check for NULL pointers
    AP_ASSERT(list != NULL);
    AP_ASSERT(item != NULL);

    apListNode* current = list->head;

    // search for the item
    while (current != NULL) {
        if (current->data == item) {
            // remove the node
            if (current->previous != NULL) {
                current->previous->next = current->next;
            } else {
                list->head = current->next;
            }

            if (current->next != NULL) {
                current->next->previous = current->previous;
            } else {
                list->tail = current->previous;
            }

            // free the node
            AP_MEM_FREE(list->malloc, current);

            // decrement the size of the list
            list->size--;

            return AP_OK;
        }

        current = current->next;
    }

    return AP_ERR_CL_LIST_REMOVE;
}

// ---------------------------------------------------------
apError ap_cl_listGet(apList* list, apUInt16 index, void** item) {
    // check for NULL pointers
    AP_ASSERT(list != NULL);
    AP_ASSERT(item != NULL);

    apListNode* current = list->tail;

    // check if the index is out of bounds
    if (index >= list->size) {
        *item = NULL;
        return AP_ERR_CL_LIST_GET;
    }

    // find the node at the specified index
    for (apUInt16 i = 0; i <= index; i++) {
        if (i == index) {
            break;
        }
        current = current->previous;
    }

    // assign the data to the item
    *item = current->data;

    return AP_OK;
}

// ---------------------------------------------------------
apUInt16 ap_cl_listGetSize(apList* list) {
    // check for NULL pointers
    AP_ASSERT(list != NULL);

    return list->size;
}

// ---------------------------------------------------------
apBool ap_cl_listIsEmpty(apList* list) {
    // check for NULL pointers
    AP_ASSERT(list != NULL);

    return list->size == 0;
}

// ---------------------------------------------------------
apListIterator* ap_cl_listIterBegin(apList* list) {
    // check for NULL pointers
    AP_ASSERT(list != NULL);

    apListIterator* iter;

    // allocate memory for the iterator
    apError err =
        ap_mem_malloc(list->malloc, (void**)&iter, sizeof(apListIterator));

    // check for allocation errors
    if (err != AP_OK) {
        return NULL;
    }

    // initialize the iterator
    iter->list = list;
    iter->node = list->tail;

    return iter;
}

// ---------------------------------------------------------
void ap_cl_listIterNext(apListIterator* iter) {
    // check for NULL pointers
    AP_ASSERT(iter != NULL);

    // move to the next node
    iter->node = iter->node->previous;
}

// ---------------------------------------------------------
apBool ap_cl_listIterEnd(apListIterator* iter) {
    // check for NULL pointers
    AP_ASSERT(iter != NULL);

    return iter->node == NULL;
}

// ---------------------------------------------------------
void* ap_cl_listIterGet(apListIterator* iter) {
    // check for NULL pointers
    AP_ASSERT(iter != NULL);

    return iter->node->data;
}
