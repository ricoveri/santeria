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
 * cl_list.h
 * ---------------
 * Standard doubly linked list implementation
 */

#ifndef AP_CL_LIST_H
#define AP_CL_LIST_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
// clang-format on

/**
 * @typedef apList
 * @brief A typedef for the apList structure.
 */
typedef struct apList apList;

/**
 * @typedef apListIterator
 * @brief A typedef for the iterator used in the list collection.
 */
typedef struct apListIterator apListIterator;

/**
 * @brief Creates a new list.
 *
 * This function initializes a new list and assigns it to the provided pointer.
 *
 * @param[out] list A pointer to a pointer that will hold the address of the
 * newly created list.
 * @param[in] allocator A pointer to a memory allocator to be used for list
 * memory management.
 *
 * @return Returns an error code of type apError indicating the success or
 * failure of the operation.
 */
apError ap_cl_listNew(apList** list, apMemoryAllocator* allocator);

/**
 * @brief Destroys the given list and frees associated memory.
 *
 * This function deallocates all memory associated with the list, including
 * the memory for the list itself and any elements contained within it.
 *
 * @param list A pointer to the list to be destroyed.
 */
void ap_cl_listDestroy(apList* list);

/**
 * @brief Inserts an item into the specified list.
 *
 * @param list A pointer to the list where the item will be inserted.
 * @param item A pointer to the item to be inserted into the list.
 * @return Returns an error code of type apError indicating the success or
 * failure of the operation.
 */
apError ap_cl_listInsert(apList* list, void* item);

/**
 * @brief Removes an item from the list.
 *
 * This function removes the specified item from the given list.
 *
 * @param list A pointer to the list from which the item will be removed.
 * @param item A pointer to the item to be removed from the list.
 * @return An error code of type apError indicating the success or failure of
 * the operation.
 */
apError ap_cl_listRemove(apList* list, void* item);

/**
 * @brief Retrieves the size of the given list.
 *
 * This function returns the number of elements currently stored in the
 * specified list.
 *
 * @param list A pointer to the list whose size is to be retrieved.
 * @return The number of elements in the list.
 */
apUInt16 ap_cl_listGetSize(apList* list);

/**
 * @brief Checks if the given list is empty.
 *
 * This function determines whether the specified list contains any elements.
 *
 * @param list A pointer to the list to be checked.
 * @return apBool Returns true if the list is empty, false otherwise.
 */
apBool ap_cl_listIsEmpty(apList* list);

/**
 * @brief Retrieves an item from the list at the specified index.
 *
 * @param list A pointer to the list from which to retrieve the item.
 * @param index The index of the item to retrieve.
 * @param item A pointer to a pointer where the retrieved item will be stored.
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_cl_listGet(apList* list, apUInt16 index, void** item);

/**
 * @brief Returns an iterator pointing to the first element in the list.
 *
 * This function initializes an iterator to the beginning of the given list.
 *
 * @param list A pointer to the list for which the iterator is to be created.
 * @return A pointer to an iterator positioned at the first element of the list.
 */
apListIterator* ap_cl_listIterBegin(apList* list);

/**
 * @brief Advances the list iterator to the next element in the list.
 *
 * This function moves the iterator to the next element in the list. If the
 * iterator is already at the end of the list, it will remain at the end.
 *
 * @param iter A pointer to the list iterator to be advanced.
 */
void ap_cl_listIterNext(apListIterator* iter);

/**
 * @brief Checks if the list iterator has reached the end of the list.
 *
 * This function determines whether the given list iterator has reached the end
 * of the list it is iterating over.
 *
 * @param iter A pointer to the list iterator to check.
 * @return apBool Returns a boolean value indicating whether the iterator is at
 * the end of the list.
 */
apBool ap_cl_listIterEnd(apListIterator* iter);

/**
 * @brief Retrieves the current element from the list iterator.
 *
 * This function returns a pointer to the current element in the list
 * that the iterator is pointing to. If the iterator is invalid or
 * points to the end of the list, the behavior is undefined.
 *
 * @param iter A pointer to the list iterator.
 * @return A pointer to the current element in the list.
 */
void* ap_cl_listIterGet(apListIterator* iter);

#endif  // AP_CL_LIST_H
