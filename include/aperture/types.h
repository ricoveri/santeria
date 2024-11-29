// FIXME: doc me
#ifndef AP_TYPES_H
#define AP_TYPES_H

// FIXME: doc me
// FIXME: implement me

#include <stdbool.h>
#include <stdint.h>

#include "prereqs.h"

// Integer types
typedef int8_t apInt8;
typedef int16_t apInt16;
typedef int32_t apInt32;
typedef int64_t apInt64;

typedef uint8_t apUInt8;
typedef uint16_t apUInt16;
typedef uint32_t apUInt32;
typedef uint64_t apUInt64;

// Boolean type
typedef bool apBool;

// error type
// FIXME: implement error types
typedef enum {
    AP_OK = 0,
    AP_ERR_PAL_INIT,  // PAL could not be initialized
    AP_PAL_QUIT,
    AP_ERR_PAL_GFX_CTX_NEW,      // Graphics context could not be created
    AP_ERR_PAL_GFX_CTX_DESTROY,  // Graphics context could not be destroyed
} apResult;

#endif
