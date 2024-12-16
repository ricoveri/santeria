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

/* types.h
 * ---------------
 * Aperture: Basic types
 */

#ifndef AP_TYPES_H
#define AP_TYPES_H

#include <stdbool.h>
#include <stdint.h>

// clang-format off
#include "aperture/prereqs.h"
// clang-format on

// Integer types
typedef int8_t apInt8;
typedef int16_t apInt16;
typedef int32_t apInt32;
typedef int64_t apInt64;

typedef uint8_t apUInt8;
typedef uint16_t apUInt16;
typedef uint32_t apUInt32;
typedef uint64_t apUInt64;

// Floating point types
typedef float apFloat32;
typedef double apFloat64;
typedef long double apFloat128;

/**
 * @brief Represents a color with red, green, and blue components.
 *
 * This structure is used to define a color in terms of its red, green, and blue
 * components, each represented by an 8-bit unsigned integer.
 */
// FIXME: move me
typedef struct {
    apUInt8 red;
    apUInt8 green;
    apUInt8 blue;
} apColor;

// Boolean type
typedef bool apBool;

#endif
