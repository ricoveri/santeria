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
 * mem_core.c
 * ---------------
 * Memory management
 */

#include <stdlib.h>

// clang-format off
#include "santeria/memory/memory.h"
#include "mem_internal.h"
// clang-format on

#ifdef SN_CONFIG_DEBUG
#define SN_MEM_DEBUG_MALLOC  // debug malloc
#endif

// snMemoryAllocator structure implementation
// ---------------------------------------------------------
typedef struct snMemoryAllocator {
#ifdef SN_MEM_DEBUG_MALLOC
    _Atomic snInt64 malloc_count;  // live allocations, shared by all threads
#endif
    void* buffer;                  // memory buffer
    void* (*malloc)(size_t size);  // malloc function
    void (*free)(void* ptr);       // free function
} snMemoryAllocator;

// ---------------------------------------------------------
snError sn_mem_allocatorNew(snMemoryAllocator** mem_allocator,
                            snMemoryAllocatorType type) {
    // sanity check
    SN_ASSERT(mem_allocator != NULL);

    // Allocate memory for the memory allocator
    *mem_allocator = (snMemoryAllocator*)malloc(sizeof(snMemoryAllocator));

    // Check if memory allocation was successful
    if (*mem_allocator == NULL) {
        SN_RETURN_ERR(SN_ERR_MEM_ALLOC_NEW,
                      "Memory: Failed to create memory allocator");
    }

    // Zero out the memory allocator
    SN_MEM_ZERO(*mem_allocator, sizeof(snMemoryAllocator));

    // Initialize the memory allocator based on the type
    SANTERIA_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wswitch-default")
    switch (type) {
        case SN_MALLOC_TYPE_NULL:
            (*mem_allocator)->buffer = NULL;
            (*mem_allocator)->malloc = sn_mem_null_malloc;
            (*mem_allocator)->free = sn_mem_null_free;
            break;
        case SN_MALLOC_TYPE_STDC:
            (*mem_allocator)->buffer = NULL;
            (*mem_allocator)->malloc = malloc;
            (*mem_allocator)->free = free;
            break;
    }
    SANTERIA_CLANG_SUPPRESS_WARNING_POP

    // Return success
    return SN_OK;
}

// ---------------------------------------------------------
snError sn_mem_calloc(snMemoryAllocator* mem_allocator, void** ptr, size_t num,
                      size_t size) {
    // sanity check
    SN_ASSERT(mem_allocator != NULL);
    SN_ASSERT(mem_allocator->malloc != NULL);
    SN_ASSERT(num > 0);
    SN_ASSERT(size > 0);

    // Calculate the total size
    size_t total_size = num * size;

    // Allocate memory using the malloc function
    *ptr = mem_allocator->malloc(total_size);

    // Check if memory allocation was successful
    if (*ptr == NULL) {
        SN_RETURN_ERR(SN_ERR_MEM_NULL, "Memory: Failed to allocate memory");
    }

    // Zero out the memory
    SN_MEM_ZERO(*ptr, total_size);

#ifdef SN_MEM_DEBUG_MALLOC
    // Increment the malloc count
    mem_allocator->malloc_count++;
#endif

    // Return success
    return SN_OK;
}

// ---------------------------------------------------------
snError sn_mem_malloc(snMemoryAllocator* mem_allocator, void** ptr,
                      size_t size) {
    // sanity check
    SN_ASSERT(mem_allocator != NULL);
    SN_ASSERT(mem_allocator->malloc != NULL);
    SN_ASSERT(ptr != NULL);
    SN_ASSERT(size > 0);

    // Allocate memory using the malloc function
    *ptr = mem_allocator->malloc(size);

    // Check if memory allocation was successful
    if (*ptr == NULL) {
        SN_RETURN_ERR(SN_ERR_MEM_NULL, "Memory: Failed to allocate memory");
    }

#ifdef SN_MEM_DEBUG_MALLOC
    // Increment the malloc count
    mem_allocator->malloc_count++;
#endif

    // Return success
    return SN_OK;
}

// ---------------------------------------------------------
void sn_mem_free(snMemoryAllocator* mem_allocator, void* ptr) {
    // sanity checks
    SN_ASSERT(mem_allocator != NULL);
    SN_ASSERT(mem_allocator->free != NULL);
    SN_ASSERT(ptr != NULL);

    // Free memory using the free function
    mem_allocator->free(ptr);

#ifdef SN_MEM_DEBUG_MALLOC
    // Decrement the malloc count
    mem_allocator->malloc_count--;
#endif
}

// ---------------------------------------------------------
void sn_mem_allocatorDestroy(snMemoryAllocator* mem_allocator) {
    if (mem_allocator) {
        free(mem_allocator);
    }
}
