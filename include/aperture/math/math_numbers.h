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
 * math.h
 * ---------------
 * Mathematics
 */

#ifndef AP_MATH_NUM_H
#define AP_MATH_NUM_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/types.h"
// clang-format on

/**
 * @brief Returns the minimum of two values.
 *
 * @param x The first value.
 * @param y The second value.
 * @return The minimum of x and y.
 */
#define AP_MATH_MIN(x, y) ((x) < (y) ? (x) : (y))

/**
 * @brief Returns the maximum of two values.
 *
 * @param x The first value.
 * @param y The second value.
 * @return The maximum of x and y.
 */
#define AP_MATH_MAX(x, y) ((x) > (y) ? (x) : (y))

/**
 * @brief Clamps a value between an upper and lower bound.
 *
 * @param x The value to clamp.
 * @param upper The upper bound.
 * @param lower The lower bound.
 * @return The clamped value.
 */
#define AP_MATH_CLAMP(x, upper, lower) \
    (AP_MATH_MIN(upper, AP_MATH_MAX(x, lower)))

/**
 * @brief Finds the closest prime number to the given integer.
 *
 * This function takes an integer `n` and returns the closest prime number.
 * If there are two prime numbers equally close, the smaller one is returned.
 *
 * @param n The integer for which to find the closest prime number.
 * @return The closest prime number to `n`.
 */
apUInt64 ap_math_getClosestPrime(apUInt64 n);

#endif  // AP_MATH_NUM_H
