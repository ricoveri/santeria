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
 * mem_core.c
 * ---------------
 * Memory management
 */

#include <stdlib.h>

// clang-format off
#include "aperture/memory/memory.h"
#include "aperture/prereqs.h"
#include "aperture/types.h"
#include "mem_internal.h"
// clang-format on

#ifdef AP_CONFIG_DEBUG
#define AP_MEM_DEBUG_MALLOC  // debug malloc
#endif

// apMemoryAllocator structure implementation
// ---------------------------------------------------------
typedef struct apMemoryAllocator {
#ifdef AP_MEM_DEBUG_MALLOC
    apInt64 malloc_count;  // number of malloc calls
#endif
    void *buffer;                  // memory buffer
    void *(*malloc)(size_t size);  // malloc function
    void (*free)(void *ptr);       // free function
} apMemoryAllocator;

// ---------------------------------------------------------
apError ap_mem_allocNew(apMemoryAllocator **mem_allocator,
                        apMemoryAllocatorType type) {
    // sanity check
    AP_ASSERT(mem_allocator != NULL);

    // Allocate memory for the memory allocator
    *mem_allocator = (apMemoryAllocator *)malloc(sizeof(apMemoryAllocator));

    // Check if memory allocation was successful
    if (*mem_allocator == NULL) {
        AP_RETURN_ERR(AP_ERR_MEM_ALLOC_NEW,
                      "Memory: Failed to create memory allocator");
    }

    // Zero out the memory allocator
    AP_MEM_ZERO(*mem_allocator, sizeof(apMemoryAllocator));

    // Initialize the memory allocator based on the type
    APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wswitch-default")
    switch (type) {
        case AP_MALLOC_NULL:
            (*mem_allocator)->buffer = NULL;
            (*mem_allocator)->malloc = ap_mem_null_malloc;
            (*mem_allocator)->free = ap_mem_null_free;
            break;
        case AP_MALLOC_STDC:
            (*mem_allocator)->buffer = NULL;
            (*mem_allocator)->malloc = malloc;
            (*mem_allocator)->free = free;
            break;
    }
    APERTURE_CLANG_SUPPRESS_WARNING_POP

    // Return success
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_mem_calloc(apMemoryAllocator *mem_allocator, void **ptr, size_t num,
                      size_t size) {
    // sanity check
    AP_ASSERT(mem_allocator != NULL);
    AP_ASSERT(mem_allocator->malloc != NULL);
    AP_ASSERT(num > 0);
    AP_ASSERT(size > 0);

    // Calculate the total size
    size_t total_size = num * size;

    // Allocate memory using the malloc function
    *ptr = mem_allocator->malloc(total_size);

    // Check if memory allocation was successful
    if (*ptr == NULL) {
        AP_RETURN_ERR(AP_ERR_MEM_NULL, "Memory: Failed to allocate memory");
    }

    // Zero out the memory
    AP_MEM_ZERO(*ptr, total_size);

#ifdef AP_MEM_DEBUG_MALLOC
    // Increment the malloc count
    mem_allocator->malloc_count++;
#endif

    // Return success
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_mem_malloc(apMemoryAllocator *mem_allocator, void **ptr,
                      size_t size) {
    // sanity check
    AP_ASSERT(mem_allocator != NULL);
    AP_ASSERT(mem_allocator->malloc != NULL);
    AP_ASSERT(ptr != NULL);
    AP_ASSERT(size > 0);

    // Allocate memory using the malloc function
    *ptr = mem_allocator->malloc(size);

    // Check if memory allocation was successful
    if (*ptr == NULL) {
        AP_RETURN_ERR(AP_ERR_MEM_NULL, "Memory: Failed to allocate memory");
    }

#ifdef AP_MEM_DEBUG_MALLOC
    // Increment the malloc count
    mem_allocator->malloc_count++;
#endif

    // Return success
    return AP_OK;
}

// ---------------------------------------------------------
void ap_mem_free(apMemoryAllocator *mem_allocator, void *ptr) {
    // sanity checks
    AP_ASSERT(mem_allocator != NULL);
    AP_ASSERT(mem_allocator->free != NULL);
    AP_ASSERT(ptr != NULL);

    // Free memory using the free function
    mem_allocator->free(ptr);

#ifdef AP_MEM_DEBUG_MALLOC
    // Decrement the malloc count
    mem_allocator->malloc_count--;
#endif
}

// ---------------------------------------------------------
void ap_mem_allocDestroy(apMemoryAllocator *mem_allocator) {
    // Check if the memory allocator is valid
    AP_ASSERT(mem_allocator != NULL);

    // Free the memory allocator
    free(mem_allocator);
}
