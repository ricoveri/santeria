// FIXME: doc me

#ifndef APERTURE_FILE_H
#define APERTURE_FILE_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/memory/memory.h"
// clang-format on

// FIXME: doc me
typedef struct apFileBuffer {
    char* data;
    size_t size;
} apFileBuffer;

// FIXME: doc me
// FIXME: please specify that buffer->data must be freed by the caller
apError ap_file_read(const char* path, apFileBuffer* buffer,
                     apMemoryAllocator* allocator);

#endif  // APERTURE_FILE_H
