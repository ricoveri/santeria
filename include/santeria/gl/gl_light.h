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
 * gl_light.h
 * ---------------
 * Graphics renderer (light description)
 */

#ifndef SN_GL_LIGHT_H
#define SN_GL_LIGHT_H

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "santeria/math/math_color.h"
#include "santeria/math/math_vector.h"
#include "santeria/types.h"
// clang-format on

/**
 * @enum snGLLightType
 * @brief The kind of light. Only spot lights exist for now; directional and
 * point lights will be new values, so the values below are stable.
 */
typedef enum snGLLightType {
    SN_GL_LIGHT_NONE = 0,  // no light: surfaces show their vertex color
    SN_GL_LIGHT_SPOT = 1,  // a cone of light from a point
} snGLLightType;

/**
 * @struct snGLLight
 * @brief A light, in world space. See sn_gl_setLight.
 *
 * A spot light shines from `position` along `direction`. A surface point
 * gets full light inside the inner cone, none outside the outer cone, and a
 * smooth blend between the two. The light also fades with distance and is
 * zero at `range`. Diffuse (Lambert) only: no specular.
 *
 * The final color of a surface point is
 * `vertexColor * (ambient + color * intensity * diffuse * cone * falloff)`.
 */
typedef struct snGLLight {
    snGLLightType type;    // SN_GL_LIGHT_SPOT
    snVector3f position;   // world-space position of the light
    snVector3f direction;  // world-space direction the cone points to (any
                           // length but zero; GL normalizes it)
    snColor3f color;       // light color
    snFloat32 intensity;   // multiplier of color (>= 0)
    snFloat32 range;       // distance where the light reaches zero (> 0)
    snFloat32 innerCone;   // half-angle in radians: full light inside it
    snFloat32 outerCone;   // half-angle in radians: no light outside it;
                           // innerCone <= outerCone < pi / 2
    snColor3f ambient;     // added to every surface, lit or not
} snGLLight;

#endif  // SN_GL_LIGHT_H
