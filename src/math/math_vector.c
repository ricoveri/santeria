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
 * math_vector.c
 * ---------------
 * Vector operations
 */

#include <math.h>

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "santeria/math/math_vector.h"
#include "santeria/types.h"
// clang-format on

// ---------------------------------------------------------
snVector3f sn_math_vector3fSub(snVector3f lhs, snVector3f rhs) {
    return (snVector3f){lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z};
}

// ---------------------------------------------------------
snFloat32 sn_math_vector3fDot(snVector3f lhs, snVector3f rhs) {
    return (lhs.x * rhs.x) + (lhs.y * rhs.y) + (lhs.z * rhs.z);
}

// ---------------------------------------------------------
snVector3f sn_math_vector3fCross(snVector3f lhs, snVector3f rhs) {
    return (snVector3f){
        (lhs.y * rhs.z) - (lhs.z * rhs.y),
        (lhs.z * rhs.x) - (lhs.x * rhs.z),
        (lhs.x * rhs.y) - (lhs.y * rhs.x),
    };
}

// ---------------------------------------------------------
snVector3f sn_math_vector3fNormalize(snVector3f vec) {
    snFloat32 len = sqrtf(sn_math_vector3fDot(vec, vec));
    if (len == 0.0F) {
        return vec;
    }
    return (snVector3f){vec.x / len, vec.y / len, vec.z / len};
}
