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
 * math_matrix.c
 * ---------------
 * 4x4 matrix operations
 */

#include <math.h>

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "santeria/math/math_matrix.h"
#include "santeria/math/math_vector.h"
#include "santeria/types.h"
// clang-format on

// ---------------------------------------------------------
void sn_math_mat4fIdentity(snMat4f* out) {
    *out = (snMat4f){{0}};
    out->m[0] = 1.0F;
    out->m[5] = 1.0F;
    out->m[10] = 1.0F;
    out->m[15] = 1.0F;
}

// ---------------------------------------------------------
void sn_math_mat4fMultiply(snMat4f* out, const snMat4f* lhs,
                           const snMat4f* rhs) {
    // Compute into a local so that out may alias lhs or rhs
    snMat4f result;
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            snFloat32 sum = 0.0F;
            for (int k = 0; k < 4; k++) {
                sum += lhs->m[(k * 4) + row] * rhs->m[(col * 4) + k];
            }
            result.m[(col * 4) + row] = sum;
        }
    }
    *out = result;
}

// ---------------------------------------------------------
void sn_math_mat4fViewProjection(snMat4f* out, const snMat4f* view,
                                 const snMat4f* proj) {
    // view acts first, so it goes on the right
    sn_math_mat4fMultiply(out, proj, view);
}

// ---------------------------------------------------------
void sn_math_mat4fTranslate(snMat4f* out, snVector3f offset) {
    sn_math_mat4fIdentity(out);
    out->m[12] = offset.x;
    out->m[13] = offset.y;
    out->m[14] = offset.z;
}

// ---------------------------------------------------------
void sn_math_mat4fRotateX(snMat4f* out, snFloat32 radians) {
    snFloat32 cosA = cosf(radians);
    snFloat32 sinA = sinf(radians);
    sn_math_mat4fIdentity(out);
    out->m[5] = cosA;
    out->m[6] = sinA;
    out->m[9] = -sinA;
    out->m[10] = cosA;
}

//---------------------------------------------------------
void sn_math_mat4Scale(snMat4f* out, snVector3f scale) {
    sn_math_mat4fIdentity(out);
    out->m[0] = scale.x;
    out->m[5] = scale.y;
    out->m[10] = scale.z;
}

// ---------------------------------------------------------
void sn_math_mat4fRotateY(snMat4f* out, snFloat32 radians) {
    snFloat32 cosA = cosf(radians);
    snFloat32 sinA = sinf(radians);
    sn_math_mat4fIdentity(out);
    out->m[0] = cosA;
    out->m[2] = -sinA;
    out->m[8] = sinA;
    out->m[10] = cosA;
}

// ---------------------------------------------------------
void sn_math_mat4fRotateZ(snMat4f* out, snFloat32 radians) {
    snFloat32 cosA = cosf(radians);
    snFloat32 sinA = sinf(radians);
    sn_math_mat4fIdentity(out);
    out->m[0] = cosA;
    out->m[1] = sinA;
    out->m[4] = -sinA;
    out->m[5] = cosA;
}

// ---------------------------------------------------------
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void sn_math_mat4fPerspective(snMat4f* out, snFloat32 fovY, snFloat32 aspect,
                              snFloat32 zNear, snFloat32 zFar) {
    snFloat32 focal = 1.0F / tanf(fovY * 0.5F);
    *out = (snMat4f){{0}};
    out->m[0] = focal / aspect;
    out->m[5] = -focal;                  // Vulkan: Y points down in clip space
    out->m[10] = zFar / (zNear - zFar);  // Vulkan: depth range 0..1
    out->m[11] = -1.0F;                  // w = -z (camera looks down -Z)
    out->m[14] = (zNear * zFar) / (zNear - zFar);
}

// ---------------------------------------------------------
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void sn_math_mat4fOrthographic(snMat4f* out, snFloat32 left, snFloat32 right,
                               snFloat32 bottom, snFloat32 top, snFloat32 zNear,
                               snFloat32 zFar) {
    *out = (snMat4f){{0}};
    out->m[0] = 2.0F / (right - left);
    out->m[5] = -2.0F / (top - bottom);   // Vulkan: Y points down in clip space
    out->m[10] = -1.0F / (zFar - zNear);  // Vulkan: depth range 0..1
    out->m[12] = -(right + left) / (right - left);
    out->m[13] = (top + bottom) / (top - bottom);
    out->m[14] = -zNear / (zFar - zNear);
    out->m[15] = 1.0F;
}

// ---------------------------------------------------------
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void sn_math_mat4fLookAt(snMat4f* out, snVector3f eye, snVector3f center,
                         snVector3f worldUp) {
    snVector3f forward =
        sn_math_vector3fNormalize(sn_math_vector3fSub(center, eye));
    snVector3f right =
        sn_math_vector3fNormalize(sn_math_vector3fCross(forward, worldUp));
    snVector3f camUp = sn_math_vector3fCross(right, forward);

    sn_math_mat4fIdentity(out);
    out->m[0] = right.x;
    out->m[4] = right.y;
    out->m[8] = right.z;
    out->m[1] = camUp.x;
    out->m[5] = camUp.y;
    out->m[9] = camUp.z;
    out->m[2] = -forward.x;
    out->m[6] = -forward.y;
    out->m[10] = -forward.z;
    out->m[12] = -sn_math_vector3fDot(right, eye);
    out->m[13] = -sn_math_vector3fDot(camUp, eye);
    out->m[14] = sn_math_vector3fDot(forward, eye);
}
