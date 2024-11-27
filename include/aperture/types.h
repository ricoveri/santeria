// FIXME: doc me
#ifndef AP_TYPES_H
#define AP_TYPES_H

#include <stdint.h>

#include "prereqs.h"

// Integer types
typedef int8_t AP_Int8;
typedef int16_t AP_Int16;
typedef int32_t AP_Int32;
typedef int64_t AP_Int64;

typedef uint8_t AP_UInt8;
typedef uint16_t AP_UInt16;
typedef uint32_t AP_UInt32;
typedef uint64_t AP_UInt64;

// typedef bool AP_Bool;
// FIXME: implement boolean

// error type
typedef enum AP_Result {
    AP_OK = 0,
    AP_ERROR = 1,
} AP_Result;

#endif
