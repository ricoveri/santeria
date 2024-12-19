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
 * memory.h
 * ---------------
 * Memory management
 */

#ifndef AP_MEMORY_H
#define AP_MEMORY_H

#include <string.h>

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
// clang-format on

/**
 * @brief Macro to zero out a memory block.
 *
 * This macro sets all bytes in the memory block pointed to by `ptr` to zero.
 *
 * @param ptr Pointer to the memory block to be zeroed.
 * @param size The size of the memory block in bytes.
 */
#define AP_MEM_ZERO(ptr, size) memset(ptr, 0, size)

/**
 * @brief Copies a block of memory from the source to the destination.
 *
 * This macro wraps the standard library function `memcpy` to copy `size` bytes
 * from the memory area pointed to by `src` to the memory area pointed to by
 * `dst`.
 *
 * @param dst Pointer to the destination memory area.
 * @param src Pointer to the source memory area.
 * @param size Number of bytes to copy.
 */
#define AP_MEM_COPY(dst, src, size) memcpy(dst, src, size)

/**
 * @brief Safely frees a memory block and sets the pointer to NULL.
 *
 * This macro checks if the given pointer is not NULL, then frees the memory
 * block using the provided allocator and sets the pointer to NULL to avoid
 * dangling references.
 *
 * @param ptr The pointer to the memory block to be freed.
 * @param alloc The allocator to be used for freeing the memory block.
 */
#define AP_MEM_FREE(ptr, alloc)  \
    if (ptr) {                   \
        ap_mem_free(alloc, ptr); \
        ptr = NULL;              \
    }

/**
 * @typedef apMemoryAllocator
 * @brief A type definition for the memory allocator structure.
 *
 * This typedef defines apMemoryAllocator as an alias for the ap_malloc
 * structure, which is used for memory allocation purposes within the Aperture
 * project.
 */
typedef struct apMemoryAllocator apMemoryAllocator;

/**
 * @enum apMemoryAllocatorType
 * @brief Defines the types of memory allocators available.
 *
 * This enumeration specifies the different types of memory allocators
 * that can be used within the aperture library.
 *
 * @var AP_MALLOC_NULL
 * Indicates that the NULL memory allocator is used for memory allocation.
 *
 * @var AP_MALLOC_STDC
 * Indicates that the standard C library malloc is used for memory allocation.
 */
typedef enum {
    AP_MALLOC_NULL,  // a memory allocator that does not allocate shit (and it's
                     // on purpose)
    AP_MALLOC_STDC,  // a memory allocator that uses libc malloc/free
} apMemoryAllocatorType;

/**
 * @brief Allocates a new memory allocator.
 *
 * This function allocates and initializes a new memory allocator of the
 * specified type.
 *
 * @param[out] mem_allocator A pointer to a pointer that will receive the newly
 * allocated memory allocator.
 * @param[in] type The type of memory allocator to create.
 *
 * @return An error code indicating the success or failure of the allocation.
 */
apError ap_mem_allocNew(apMemoryAllocator **mem_allocator,
                        apMemoryAllocatorType type);

/**
 * @brief Destroys the specified memory allocator and releases any associated
 * resources.
 *
 * This function is responsible for cleaning up and deallocating any resources
 * associated with the given memory allocator. After calling this function, the
 * memory allocator should not be used again.
 *
 * @param mem_allocator A pointer to the memory allocator to be destroyed.
 */
void ap_mem_allocDestroy(apMemoryAllocator *mem_allocator);

/**
 * @brief Allocates a block of memory of the specified size.
 *
 * This function allocates a block of memory of the specified size using the
 * provided memory allocator. The allocated memory is returned through the
 * pointer provided by the caller.
 *
 * @param mem_allocator A pointer to the memory allocator to use for the
 * allocation.
 * @param ptr A pointer to a pointer where the address of the allocated memory
 *            block will be stored.
 * @param size The size of the memory block to allocate, in bytes.
 *
 * @return An error code indicating the success or failure of the allocation.
 */
apError ap_mem_malloc(apMemoryAllocator *mem_allocator, void **ptr,
                      size_t size);

/**
 * @brief Allocates memory for an array of elements and initializes it to zero.
 *
 * This function allocates memory for an array of `num` elements, each of `size`
 * bytes, and initializes all bytes in the allocated memory to zero. The
 * allocated memory is returned via the `ptr` parameter.
 *
 * @param mem_allocator A pointer to the memory allocator to use for the
 * allocation.
 * @param ptr A pointer to a pointer where the address of the allocated memory
 * will be stored.
 * @param num The number of elements to allocate.
 * @param size The size of each element in bytes.
 * @return An error code of type `apError` indicating the success or failure of
 * the allocation.
 */
apError ap_mem_calloc(apMemoryAllocator *mem_allocator, void **ptr, size_t num,
                      size_t size);

/**
 * @brief Frees a previously allocated memory block.
 *
 * This function releases the memory block pointed to by `ptr` that was
 * previously allocated using the specified memory allocator.
 *
 * @param mem_allocator A pointer to the memory allocator used to allocate the
 * memory.
 * @param ptr A pointer to the memory block to be freed.
 */
void ap_mem_free(apMemoryAllocator *mem_allocator, void *ptr);

#endif  // AP_MEMORY_H
