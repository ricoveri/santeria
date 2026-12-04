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
 * math_numbers.h
 * ---------------
 * Mathematics
 */

#ifndef SN_MATH_NUM_H
#define SN_MATH_NUM_H

// clang-format off
#include "santeria/prereqs.h"
// clang-format on

/**
 * @brief Returns the minimum of two values.
 *
 * @param x The first value.
 * @param y The second value.
 * @return The minimum of x and y.
 */
#define SN_MATH_MIN(x, y) ((x) < (y) ? (x) : (y))

/**
 * @brief Returns the maximum of two values.
 *
 * @param x The first value.
 * @param y The second value.
 * @return The maximum of x and y.
 */
#define SN_MATH_MAX(x, y) ((x) > (y) ? (x) : (y))

/**
 * @brief Clamps a value between a lower and upper bound.
 *
 * @param x The value to clamp.
 * @param lower The lower bound.
 * @param upper The upper bound.
 * @return The clamped value.
 */
#define SN_MATH_CLAMP(x, lower, upper) \
    (SN_MATH_MAX(lower, SN_MATH_MIN(x, upper)))

/**
 * @brief Finds the closest prime number to the given integer.
 *
 * This function takes an integer `n` and returns the closest prime number.
 * If there are two prime numbers equally close, the smaller one is returned.
 *
 * @param n The integer for which to find the closest prime number.
 * @return The closest prime number to `n`.
 */
snUInt64 sn_math_getClosestPrime(snUInt64 n);

/**
 * @brief The constant pi as a single-precision float.
 *
 * Defined here because `M_PI` is not part of standard C17.
 */
#define SN_MATH_PI 3.14159265358979323846F

/**
 * @brief Converts an angle from degrees to radians.
 *
 * @param degrees The angle in degrees.
 * @return The angle in radians.
 */
snFloat32 sn_math_degToRad(snFloat32 degrees);

#endif  // SN_MATH_NUM_H
