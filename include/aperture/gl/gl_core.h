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
 * gl_core.h
 * ---------------
 * Graphics renderer (core functions)
 */

// FIXME: doc me

#ifndef AP_GL_CORE_H
#define AP_GL_CORE_H

// clang-format off
#include "aperture/pal/pal_gfx.h"
#include "aperture/prereqs.h"
#include "aperture/types.h"
#include "aperture/error.h"
#include "aperture/pal/pal.h"
// clang-format on

typedef struct apGLInitParams {
    apMemoryAllocator* allocator;
} apGLInitParams;

apError ap_gl_init(apGLInitParams* params);
void ap_gl_shutDown(void);

#endif /* AP_GL_H */
