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
 * pal_gfx.h
 * ---------------
 * PAL: Graphics platform
 */

#ifndef AP_PAL_GFX_H
#define AP_PAL_GFX_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/types.h"
#include "aperture/pal/pal_core.h"
// clang-format on

/**
 * @typedef apGfxCtx
 * @brief A structure representing the graphics context in the Aperture library.
 */
typedef struct apGfxCtx apGfxCtx;

/**
 * @struct apGfxCtxOpts
 * @brief Structure to hold graphics context options.
 *
 * This structure contains options for configuring a graphics context,
 * including the width, height, and title of the context.
 *
 * @var apGfxCtxOpts::width
 * Width of the graphics context.
 *
 * @var apGfxCtxOpts::height
 * Height of the graphics context.
 *
 * @var apGfxCtxOpts::title
 * Title of the graphics context window.
 */
typedef struct {
    apUInt16 width;     // context width
    apUInt16 height;    // context height
    const char *title;  // context title (window title)
} apGfxCtxOpts;

/**
 * @brief Creates a new graphics context.
 *
 * This function initializes a new graphics context with the specified options.
 *
 * @param[out] ctx A pointer to a pointer that will receive the newly created
 * graphics context.
 * @param[in] opts A pointer to a structure containing the options for the
 * graphics context.
 *
 * @return An apError indicating the success or failure of the operation.
 */
apError ap_pal_gfxCtxNew(apGfxCtx **ctx, apGfxCtxOpts *opts);

/**
 * @brief Destroys the given graphics context.
 *
 * This function releases all resources associated with the specified
 * graphics context.
 *
 * @param ctx A pointer to the graphics context to be destroyed.
 */
void ap_pal_gfxCtxDestroy(apGfxCtx *ctx);

/**
 * @brief Displays the given graphics context.
 *
 * This function shows the specified graphics context, making it visible
 * for rendering operations.
 *
 * @param ctx A pointer to the graphics context to be displayed.
 */
void ap_pal_gfxCtxShow(apGfxCtx *ctx);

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

#endif  // AP_PAL_GFX_H
