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
 * cl_list.c
 * ---------------
 * Standard doubly linked list implementation
 */

// clang-format off
#include "santeria/memory/memory.h"
#include "santeria/collection/cl_list.h"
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
 * @struct snList
 * @brief A structure representing a doubly linked list.
 *
 * This structure defines a doubly linked list with pointers to the head and
 * tail nodes, the size of the list, and a memory allocator for dynamic memory
 * management.
 *
 * @var snList::head
 * Pointer to the first node in the list.
 *
 * @var snList::tail
 * Pointer to the last node in the list.
 *
 * @var snList::size
 * The number of nodes in the list.
 *
 * @var snList::malloc
 * Pointer to a memory allocator used for dynamic memory management.
 */
typedef struct snList {
    apListNode* head;
    apListNode* tail;
    snUInt16 size;
    snMemoryAllocator* malloc;
} snList;

/**
 * @struct snListIterator
 * @brief Iterator for traversing an snList.
 *
 * This structure is used to iterate over the elements of an snList.
 *
 * @var snListIterator::list
 * Pointer to the snList being iterated.
 *
 * @var snListIterator::node
 * Pointer to the current node in the snList.
 */
typedef struct snListIterator {
    snList* list;
    apListNode* node;
} snListIterator;

// ---------------------------------------------------------
snError sn_cl_listNew(snList** list, snMemoryAllocator* allocator) {
    snList* new_list;

    // check for NULL pointers
    SN_ASSERT(list != NULL);
    SN_ASSERT(allocator != NULL);

    // bootstrap the list by using its own allocator
    sn_mem_malloc(allocator, (void**)&new_list, sizeof(snList));

    // check for allocation errors
    if (new_list == NULL) {
        *list = NULL;
        SN_RETURN_ERR(SN_ERR_CL_LIST_NEW,
                      "CL: Failed to allocate memory for the list");
    }

    // zero out the memory
    // this will set all pointers to NULL
    // also sets the size to 0
    SN_MEM_ZERO(new_list, sizeof(snList));

    // assign the allocator
    new_list->malloc = allocator;

    // assign the new list to the pointer
    *list = new_list;

    // return results
    return SN_OK;
}

// ---------------------------------------------------------
void sn_cl_listDestroy(snList* list) {
    apListNode* current = list->head;
    apListNode* next;

    // check for NULL pointers
    SN_ASSERT(list != NULL);

    // free all nodes
    while (current != NULL) {
        next = current->next;
        SN_MEM_FREE(list->malloc, current);
        current = next;
    }

    // free the list
    SN_MEM_FREE(list->malloc, list);
}

// ---------------------------------------------------------
snError sn_cl_listInsert(snList* list, void* item) {
    apListNode* new_node;

    // check for NULL pointers
    SN_ASSERT(list != NULL);
    SN_ASSERT(item != NULL);

    // allocate memory for the new node
    snError err =
        sn_mem_malloc(list->malloc, (void**)&new_node, sizeof(apListNode));

    // check for allocation errors
    if (err != SN_OK) {
        SN_RETURN_ERR(SN_ERR_CL_LIST_INSERT,
                      "CL: Failed to allocate memory for the new node");
    }

    // zero out the memory
    // this will set all pointers to NULL
    SN_MEM_ZERO(new_node, sizeof(apListNode));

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

    return SN_OK;
}

// ---------------------------------------------------------
snError sn_cl_listRemove(snList* list, void* item) {
    // check for NULL pointers
    SN_ASSERT(list != NULL);
    SN_ASSERT(item != NULL);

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
            SN_MEM_FREE(list->malloc, current);

            // decrement the size of the list
            list->size--;

            return SN_OK;
        }

        current = current->next;
    }

    return SN_ERR_CL_LIST_REMOVE;
}

// ---------------------------------------------------------
snError ap_cl_listGet(snList* list, snUInt16 index, void** item) {
    // check for NULL pointers
    SN_ASSERT(list != NULL);
    SN_ASSERT(item != NULL);

    apListNode* current = list->tail;

    // check if the index is out of bounds
    if (index >= list->size) {
        *item = NULL;
        return SN_ERR_CL_LIST_GET;
    }

    // find the node at the specified index
    for (snUInt16 i = 0; i <= index; i++) {
        if (i == index) {
            break;
        }
        current = current->previous;
    }

    // assign the data to the item
    *item = current->data;

    return SN_OK;
}

// ---------------------------------------------------------
snUInt16 sn_cl_listGetSize(snList* list) {
    // check for NULL pointers
    SN_ASSERT(list != NULL);

    return list->size;
}

// ---------------------------------------------------------
snBool ap_cl_listIsEmpty(snList* list) {
    // check for NULL pointers
    SN_ASSERT(list != NULL);

    return list->size == 0;
}

// ---------------------------------------------------------
snListIterator* ap_cl_listIterBegin(snList* list) {
    // check for NULL pointers
    SN_ASSERT(list != NULL);

    snListIterator* iter;

    // allocate memory for the iterator
    snError err =
        sn_mem_malloc(list->malloc, (void**)&iter, sizeof(snListIterator));

    // check for allocation errors
    if (err != SN_OK) {
        return NULL;
    }

    // initialize the iterator
    iter->list = list;
    iter->node = list->tail;

    return iter;
}

// ---------------------------------------------------------
void ap_cl_listIterNext(snListIterator* iter) {
    // check for NULL pointers
    SN_ASSERT(iter != NULL);

    // move to the next node
    iter->node = iter->node->previous;
}

// ---------------------------------------------------------
snBool ap_cl_listIterEnd(snListIterator* iter) {
    // check for NULL pointers
    SN_ASSERT(iter != NULL);

    return iter->node == NULL;
}

// ---------------------------------------------------------
void* ap_cl_listIterGet(snListIterator* iter) {
    // check for NULL pointers
    SN_ASSERT(iter != NULL);

    return iter->node->data;
}
