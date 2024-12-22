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
 * pal_internal.h
 * ---------------
 * PAL: Internal functions
 */

#ifndef AP_PALINTERNAL_H
#define AP_PALINTERNAL_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/collection/collection.h"
#include "aperture/memory/memory.h"

//////////////////////////
// Core subsystem
//////////////////////////

// SDL3
// -----
// see: https://wiki.libsdl.org/SDL3/README
// see: https://wiki.libsdl.org/SDL3/README/migration
APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Weverything")
#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
APERTURE_CLANG_SUPPRESS_WARNING_POP

// forward declarations
// in order to keep the header file clean and internal
// FIXME: maybe we should have all forward declarations in prereqs.h
typedef struct apGfxCtx apGfxCtx;

// clang-format on

/**
 * @brief Sets the memory allocator for the graphics low level subsystem.
 *
 * This function allows the user to specify a custom memory allocator
 * to be used by the graphics subsystem. This can be useful for
 * integrating with custom memory management systems or for tracking
 * memory usage.
 *
 * @param allocator A pointer to the memory allocator to be used.
 */
void ap_pal_gfxSetMemoryAllocator(apMemoryAllocator *allocator);

/**
 * @brief Retrieves the Vulkan instance extensions required by the PAL graphics
 * module.
 *
 * This function provides the Vulkan instance extensions that are required by
 * the PAL (Platform Abstraction Layer) graphics module. The extensions are
 * returned as an array of strings, and the number of extensions is also
 * provided.
 *
 * @param[out] extensions A pointer to an array of strings that will be filled
 * with the required Vulkan instance extensions.
 * @param[out] count A pointer to an unsigned integer that will be filled with
 * the number of required Vulkan instance extensions.
 *
 * @return An error code of type apError indicating the success or failure of
 * the operation.
 */
apError ap_pal_gfxGetRequiredVkInstanceExt(const char *const **extensions,
                                           apUInt32 *count);

/**
 * @brief Creates a Vulkan surface for the given graphics context.
 *
 * This function initializes a Vulkan surface using the provided graphics
 * context and Vulkan instance.
 *
 * @param ctx Pointer to the graphics context.
 * @param instance The Vulkan instance to be used for surface creation.
 * @param surface Pointer to the Vulkan surface handle that will be created.
 * @return Returns an error code of type apError indicating the success or
 * failure of the surface creation.
 */
apError ap_pal_gfxCreateVkSurface(apGfxCtx *ctx, VkInstance instance,
                                  VkSurfaceKHR *surface);

#endif  // AP_PALINTERNAL_H
