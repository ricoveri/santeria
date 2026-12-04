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
 * math_color.h
 * ---------------
 * Color types
 */

#ifndef SN_MATH_COLOR_H
#define SN_MATH_COLOR_H

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "santeria/types.h"
// clang-format on

/**
 * @struct snColor3f
 * @brief An RGB color with floating-point channels.
 *
 * Exactly 12 bytes with no padding, so it can be used directly in GPU vertex
 * layouts (see `snGLVertex`).
 */
typedef struct {
    snFloat32 r;
    snFloat32 g;
    snFloat32 b;
} snColor3f;

SN_STATIC_ASSERT(sizeof(snColor3f) == 12, "snColor3f must be 12 bytes");

#endif  // SN_MATH_COLOR_H
