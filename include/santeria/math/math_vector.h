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
 * math_vector.h
 * ---------------
 * Vector types and operations
 */

#ifndef SN_MATH_VECTOR_H
#define SN_MATH_VECTOR_H

// clang-format off
#include "santeria/prereqs.h"
// clang-format on

/**
 * @struct snVector2f
 * @brief A structure representing a 2D vector with floating-point components.
 *
 * This structure is used to represent a 2-dimensional vector with
 * components of type snFloat32.
 *
 */
typedef struct {
    snFloat32 x;
    snFloat32 y;
} snVector2f;

/**
 * @struct snVector2u
 * @brief A structure representing a 2D vector with unsigned integer components.
 *
 * This structure is used to represent a 2-dimensional vector with
 * unsigned 32-bit integer components.
 *
 */
typedef struct {
    snUInt32 x;
    snUInt32 y;
} snVector2u;

/**
 * @struct snVector3f
 * @brief A 3D vector with floating-point components.
 *
 * Exactly 12 bytes with no padding, so it can be used directly in GPU vertex
 * layouts (see `snGLVertex`).
 */
typedef struct {
    snFloat32 x;
    snFloat32 y;
    snFloat32 z;
} snVector3f;

SN_STATIC_ASSERT(sizeof(snVector3f) == 12, "snVector3f must be 12 bytes");

/**
 * @brief Subtracts two 3D vectors.
 *
 * @param lhs The vector to subtract from.
 * @param rhs The vector to subtract.
 * @return `lhs - rhs`.
 */
snVector3f sn_math_vector3fSub(snVector3f lhs, snVector3f rhs);

/**
 * @brief Computes the dot product of two 3D vectors.
 *
 * @param lhs The first vector.
 * @param rhs The second vector.
 * @return `lhs . rhs`.
 */
snFloat32 sn_math_vector3fDot(snVector3f lhs, snVector3f rhs);

/**
 * @brief Computes the cross product of two 3D vectors (right-handed).
 *
 * @param lhs The first vector.
 * @param rhs The second vector.
 * @return `lhs x rhs`. For example, x cross y gives z.
 */
snVector3f sn_math_vector3fCross(snVector3f lhs, snVector3f rhs);

/**
 * @brief Scales a 3D vector to unit length.
 *
 * @param vec The vector to normalize.
 * @return `vec` divided by its length. A zero-length vector is returned
 * unchanged, so the result never contains NaN.
 */
snVector3f sn_math_vector3fNormalize(snVector3f vec);

#endif  // SN_MATH_VECTOR_H
