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
 * math_vector.h
 * ---------------
 * Error handling
 */

#ifndef APERTURE_MATH_VECTOR_H
#define APERTURE_MATH_VECTOR_H

// clang-format off
#include "aperture/prereqs.h"
// clang-format on

/**
 * @struct apVector2f
 * @brief A structure representing a 2D vector with floating-point components.
 *
 * This structure is used to represent a 2-dimensional vector with
 * components of type apFloat32.
 *
 */
typedef struct {
    apFloat32 x;
    apFloat32 y;
} apVector2f;

/**
 * @struct apVector2u
 * @brief A structure representing a 2D vector with unsigned integer components.
 *
 * This structure is used to represent a 2-dimensional vector with
 * unsigned 32-bit integer components.
 *
 */
typedef struct {
    apUInt32 x;
    apUInt32 y;
} apVector2u;

#endif  // APERTURE_MATH_VECTOR_H
