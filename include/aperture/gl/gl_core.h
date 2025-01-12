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
 * gl_core.h
 * ---------------
 * Graphics renderer (core functions)
 */

#ifndef SN_GL_CORE_H
#define SN_GL_CORE_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
// clang-format on

/**
 * @struct snGLInitParams
 * @brief Structure to hold initialization parameters for the renderer.
 *
 * This structure contains parameters required for initializing the renderer.
 *
 * @var snGLInitParams::allocator
 * Pointer to a memory allocator used for managing memory allocations.
 */
typedef struct snGLInitParams {
    snMemoryAllocator* allocator;
} snGLInitParams;

/**
 * @brief Initializes the renderer.
 *
 * This function sets up the the renderer using the provided
 * initialization parameters. It must be called before any other the renderer
 * functions are used.
 *
 * @param params A pointer to an snGLInitParams structure containing the
 *               initialization parameters.
 * @return An snError code indicating the success or failure of the
 *         initialization process.
 */
snError ap_gl_init(snGLInitParams* params);

/**
 * @brief Shuts down the the renderer and releases any associated
 * resources.
 *
 * This function should be called when the application is closing or when
 * the renderer is no longer needed. It ensures that all resources
 * allocated by the the renderer are properly released.
 */
void ap_gl_shutDown(void);

/**
 * @brief Renders a single frame.
 *
 * This function renders a single frame of the scene. It should be called
 * once per frame to update the display.
 */
void ap_gl_renderOneFrame(void);

#endif  // SN_GL_CORE_H
