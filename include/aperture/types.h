// FIXME: doc me
#ifndef AP_TYPES_H
#define AP_TYPES_H

// FIXME: doc me
// FIXME: implement me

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

// typedef bool AP_Bool;
// FIXME: implement boolean

// error type
// FIXME: implement error types
typedef enum {
    AP_OK = 0,
    AP_ERROR = 1,
} apResult;

#endif
