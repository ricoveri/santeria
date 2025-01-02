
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
 * file.c
 * ---------------
 * File handling
 */

#include <stdio.h>

// clang-format off
#include "aperture/file.h"
#include "aperture/memory/memory.h"
#include "aperture/error.h"
// clang-format on

// ---------------------------------------------------------
apError ap_file_read(const char* path, apFileBuffer* buffer,
                     apMemoryAllocator* allocator) {
    // sanity checks
    AP_ASSERT(path);
    AP_ASSERT(buffer);
    AP_ASSERT(allocator);

    // open the file
    FILE* file;
#ifdef AP_HAS_fopen_s
    if (fopen_s(&file, path, "rb") != 0) {
        AP_RETURN_ERR(AP_ERR_FILE_OPEN, "failed to open file: %s", path);
    }
#else
    file = fopen(path, "rb");
    if (!file) {
        AP_RETURN_ERR(AP_ERR_FILE_OPEN, "failed to open file: %s", path);
    }
#endif

    // get the file size
    if (fseek(file, 0, SEEK_END) != 0) {
        (void)fclose(file);
        AP_RETURN_ERR(AP_ERR_FILE_SEEK,
                      "failed to seek to the end of the file");
    }

    long file_size = ftell(file);

    // seek back to the beginning of the file
    if (fseek(file, 0, SEEK_SET)) {
        (void)fclose(file);
        AP_RETURN_ERR(AP_ERR_FILE_SEEK,
                      "failed to seek to the beginning of the file");
    }

    // allocate memory for the data inside the buffer
    apError err = ap_mem_malloc(allocator, (void**)&(buffer->data), file_size);
    if (err != AP_OK) {
        (void)fclose(file);
        AP_RETURN_ERR((AP_ERR_FILE_READ), "failed to allocate memory for file");
    }
    buffer->size = file_size;  // set the size of the buffer

    // read the file into the buffer
    size_t bytes_read = fread(buffer->data, 1, file_size, file);
    if (bytes_read != (size_t)file_size) {
        (void)fclose(file);
        AP_MEM_FREE(allocator, buffer->data);
        AP_RETURN_ERR(AP_ERR_FILE_READ, "failed to read file");
    }

    // close the file
    (void)fclose(file);

    // all good
    return AP_OK;
}
