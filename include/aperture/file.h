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
 * file.h
 * ---------------
 * File system handling
 */

#ifndef SN_FILE_H
#define SN_FILE_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
// clang-format on

/**
 * @struct snFileBuffer
 * @brief A structure to hold file data in a buffer.
 *
 * This structure is used to store the contents of a file in memory.
 * It contains a pointer to the data and the size of the data.
 *
 * @var snFileBuffer::data
 * Pointer to the file data.
 *
 * @var snFileBuffer::size
 * Size of the file data in bytes.
 */
typedef struct snFileBuffer {
    char* data;
    size_t size;
} snFileBuffer;

/**
 * @brief Reads the contents of a file into a buffer.
 *
 * This function reads the contents of the file specified by the given path
 * and stores it in the provided buffer. The memory for the buffer is allocated
 * using the specified memory allocator.
 *
 * @note: The buffer must be freed by the caller using the memory allocator.
 * @see: ap_mem_free
 *
 * @param path The path to the file to be read.
 * @param buffer A pointer to an snFileBuffer structure where the file contents
 *               will be stored.
 * @param allocator A pointer to an apMemoryAllocator structure used to allocate
 *                  memory for the buffer.
 * @return An apError code indicating the success or failure of the operation.
 */
apError ap_file_read(const char* path, snFileBuffer* buffer,
                     apMemoryAllocator* allocator);

#endif  // SN_FILE_H
