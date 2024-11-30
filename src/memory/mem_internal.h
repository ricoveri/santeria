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
 * mem_internal.h
 * ---------------
 * Memory management (internal functions)
 */

#ifndef AP_MEMINTERNAL_H
#define AP_MEMINTERNAL_H

#include "aperture/prereqs.h"

// NULL memory allocator implementation
// ---------------------------------------------------------

/**
 * @brief Allocates a block of memory of the specified size and initializes it
to zero.
 *
 * This function does not allocate shit, it always returns NULL.
 * This allocator is mostly used to test edge case scenarios.
 *
 * @param size The size of the memory block to allocate, in bytes.
 * @return NULL
 */
void *ap_mem_null_malloc(size_t size);

/**
 * @brief Pretends to free the memory pointed to by ptr and sets the pointer to
 * NULL.
 *
 * This function is used to safely free dynamically allocated memory and
 * ensure that the pointer is set to NULL to avoid dangling pointer issues.
 *
 * @param ptr A pointer to the memory to be freed. If ptr is NULL, no action is
 * taken.
 */
void ap_mem_null_free(void *ptr);

#endif  // AP_MEMINTERNAL_H
