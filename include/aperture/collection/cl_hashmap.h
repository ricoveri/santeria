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
 * cl_hashmap.h
 * ---------------
 * Standard hashmap implementation
 */

#ifndef AP_CL_HMAP_H
#define AP_CL_HMAP_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/types.h"
#include "aperture/memory/memory.h"
// clang-format on

/**
 * @typedef apHashMap
 * @brief A type definition for the apHashMap structure.
 */
typedef struct apHashMap apHashMap;

/**
 * @brief Creates a new hash map.
 *
 * This function initializes a new hash map with the specified size and memory
 * allocator.
 *
 * @param[out] hmap Pointer to the location where the newly created hash map
 * will be stored.
 * @param[in] size The initial size of the hash map.
 * @param[in] allocator Pointer to the memory allocator to be used for the hash
 * map.
 *
 * @return Returns an error code of type apError indicating the success or
 * failure of the operation.
 */
apError ap_cl_hmapNew(apHashMap** hmap, size_t size,
                      apMemoryAllocator* allocator);

/**
 * @brief Destroys the given hash map and frees associated memory.
 *
 * This function deallocates all memory associated with the hash map,
 * including the memory for the hash map structure itself and any
 * elements stored within it.
 *
 * @param hmap A pointer to the hash map to be destroyed.
 */
void ap_cl_hmapDestroy(apHashMap* hmap);

/**
 * @brief Inserts/updates a key-value pair into the hash map.
 *
 * This function inserts a key-value pair into the specified hash map. If the
 * key already exists in the hash map, the value will be updated.
 *
 * @param hmap A pointer to the hash map where the key-value pair will be
 * inserted.
 * @param key A constant character pointer representing the key to be inserted.
 * @param value A pointer to the value to be associated with the key.
 * @return An error code of type apError indicating the success or failure of
 * the operation.
 */
apError ap_cl_hmapUpsert(apHashMap* hmap, const char* key, void* value);

/**
 * @brief Removes an entry from the hash map.
 *
 * This function removes the entry associated with the specified key from the
 * given hash map.
 *
 * @param hmap A pointer to the hash map from which the entry should be removed.
 * @param key The key of the entry to be removed.
 * @return Returns an error code indicating the success or failure of the
 * operation.
 */
apError ap_cl_hmapRemove(apHashMap* hmap, const char* key);

/**
 * @brief Retrieves the value associated with the specified key from the hash
 * map.
 *
 * This function searches the hash map for the given key and, if found, returns
 * the associated value. If the key is not found, an error code is returned.
 *
 * @param hmap A pointer to the hash map from which to retrieve the value.
 * @param key The key whose associated value is to be retrieved.
 * @param value A pointer to a pointer where the retrieved value will be stored.
 *              If the key is found, this pointer will be updated to point to
 * the value associated with the key.
 *
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_cl_hmapGet(apHashMap* hmap, const char* key, void** value);

/**
 * @brief Returns the size of the hash map.
 *
 * This function returns the number of elements currently stored in the hash
 * map.
 *
 * @param hmap A pointer to the hash map for which the size should be retrieved.
 * @return The size of the hash map.
 */
size_t ap_cl_hmapGetSize(apHashMap* hmap);

#endif  // AP_CL_HMAP_H
