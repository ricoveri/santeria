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
 * math_matrix.h
 * ---------------
 * 4x4 matrix type and operations
 *
 * Conventions: column-major storage, column vectors (`M = T * R * S` applies
 * scale first), right-handed world. Projection targets Vulkan clip space:
 * depth 0..1 and Y pointing down.
 */

#ifndef SN_MATH_MATRIX_H
#define SN_MATH_MATRIX_H

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "santeria/math/math_vector.h"
#include "santeria/types.h"
// clang-format on

/**
 * @struct snMat4f
 * @brief A 4x4 matrix of floats in column-major order.
 *
 * Element (row r, column c) is `m[c * 4 + r]`, the layout GLSL's `mat4`
 * expects.
 */
typedef struct snMat4f {
    snFloat32 m[16];  // column-major
} snMat4f;

SN_STATIC_ASSERT(sizeof(snMat4f) == 64, "snMat4f must be 64 bytes");

/**
 * @brief Writes the identity matrix.
 *
 * @param out The matrix to write.
 */
void sn_math_mat4fIdentity(snMat4f* out);

/**
 * @brief Multiplies two matrices: `out = lhs * rhs`.
 *
 * Applied to a vector, `rhs` acts first, then `lhs`. `out` may point to the
 * same matrix as `lhs` or `rhs`.
 *
 * @param out The result.
 * @param lhs The left operand.
 * @param rhs The right operand.
 */
void sn_math_mat4fMultiply(snMat4f* out, const snMat4f* lhs,
                           const snMat4f* rhs);

/**
 * @brief Writes a view-projection matrix: `out = proj * view`.
 *
 * Applied to a vector, `view` acts first, then `proj`. Prefer this over
 * sn_math_mat4fMultiply when building the matrix for
 * sn_gl_setViewProjection: the swapped product compiles and runs but draws
 * a wrong picture. `out` may point to the same matrix as `view` or `proj`.
 *
 * @param out The result.
 * @param view The view matrix (for example from sn_math_mat4fLookAt).
 * @param proj The projection matrix (for example from
 * sn_math_mat4fPerspective).
 */
void sn_math_mat4fViewProjection(snMat4f* out, const snMat4f* view,
                                 const snMat4f* proj);

/**
 * @brief Writes a translation matrix.
 *
 * @param out The matrix to write.
 * @param offset The translation.
 */
void sn_math_mat4fTranslate(snMat4f* out, snVector3f offset);

/**
 * @brief Writes a rotation matrix about the X axis.
 *
 * Positive angles turn counter-clockwise when looking down the axis towards
 * the origin.
 *
 * @param out The matrix to write.
 * @param radians The rotation angle in radians.
 */
void sn_math_mat4fRotateX(snMat4f* out, snFloat32 radians);

/**
 * @brief Writes a rotation matrix about the Y axis.
 *
 * Positive angles turn counter-clockwise when looking down the axis towards
 * the origin.
 *
 * @param out The matrix to write.
 * @param radians The rotation angle in radians.
 */
void sn_math_mat4fRotateY(snMat4f* out, snFloat32 radians);

/**
 * @brief Writes a rotation matrix about the Z axis.
 *
 * Positive angles turn counter-clockwise when looking down the axis towards
 * the origin.
 *
 * @param out The matrix to write.
 * @param radians The rotation angle in radians.
 */
void sn_math_mat4fRotateZ(snMat4f* out, snFloat32 radians);

/**
 * @brief Writes a scale matrix.
 *
 * @param out The matrix to write.
 * @param scale The scale factors.
 */
void sn_math_mat4Scale(snMat4f* out, snVector3f scale);

/**
 * @brief Writes a scale matrix.
 *
 * @param out The matrix to write.
 * @param scale The scale factors.
 */
#define SN_MATH_MAT4_SCALE_UNIFORM(out, scale) \
    sn_math_mat4Scale(out, (snVector3f){scale, scale, scale})

/**
 * @brief Writes a perspective projection matrix for Vulkan.
 *
 * The camera looks down -Z. Points at `z = -zNear` map to depth 0 and points
 * at `z = -zFar` to depth 1. Y is flipped so that +Y in view space points up
 * on screen.
 *
 * @param out The matrix to write.
 * @param fovY The vertical field of view in radians.
 * @param aspect The viewport width divided by its height.
 * @param zNear The distance to the near plane (> 0).
 * @param zFar The distance to the far plane (> zNear).
 */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void sn_math_mat4fPerspective(snMat4f* out, snFloat32 fovY, snFloat32 aspect,
                              snFloat32 zNear, snFloat32 zFar);

/**
 * @brief Writes an orthographic projection matrix for Vulkan.
 *
 * The camera looks down -Z with no perspective: the box from
 * `(left, bottom, -zNear)` to `(right, top, -zFar)` fills the viewport.
 * Points at `z = -zNear` map to depth 0 and points at `z = -zFar` to depth
 * 1. Y is flipped so that +Y in view space points up on screen. `zNear` and
 * `zFar` may be negative, which puts the near plane behind the camera.
 *
 * GL starts every frame with
 * `sn_math_mat4fOrthographic(out, -1, 1, -1, 1, -1, 1)` as its
 * view-projection.
 *
 * @param out The matrix to write.
 * @param left The X of the left edge.
 * @param right The X of the right edge (!= left).
 * @param bottom The Y of the bottom edge.
 * @param top The Y of the top edge (!= bottom).
 * @param zNear The distance to the near plane.
 * @param zFar The distance to the far plane (!= zNear).
 */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void sn_math_mat4fOrthographic(snMat4f* out, snFloat32 left, snFloat32 right,
                               snFloat32 bottom, snFloat32 top, snFloat32 zNear,
                               snFloat32 zFar);

/**
 * @brief Writes a right-handed view matrix.
 *
 * The resulting camera sits at `eye`, looks towards `center` (down its own
 * -Z) and has `worldUp` pointing roughly up. `worldUp` must not be parallel
 * to `center - eye`.
 *
 * @param out The matrix to write.
 * @param eye The camera position.
 * @param center The point the camera looks at.
 * @param worldUp The world up direction.
 */
// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void sn_math_mat4fLookAt(snMat4f* out, snVector3f eye, snVector3f center,
                         snVector3f worldUp);

#endif  // SN_MATH_MATRIX_H
