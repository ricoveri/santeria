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
 * pal_gfx.h
 * ---------------
 * PAL: Graphics platform
 */

#ifndef SN_PAL_GFX_H
#define SN_PAL_GFX_H

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
// clang-format on

/**
 * @typedef snPALGraphicsContext
 * @brief A structure representing the graphics context in the Santería library.
 */
typedef struct snPALGraphicsContext snPALGraphicsContext;

/**
 * @struct snPALGraphicsContextNewParams
 * @brief Structure to hold graphics context options.
 *
 * This structure contains options for configuring a graphics context,
 * including the width, height, and title of the context.
 *
 * @var snPALGraphicsContextNewParams::width
 * Width of the graphics context.
 *
 * @var snPALGraphicsContextNewParams::height
 * Height of the graphics context.
 *
 * @var snPALGraphicsContextNewParams::title
 * Title of the graphics context window.
 *
 * @var snPALGraphicsContextNewParams::enable_gl
 * Whether the context is used by the gl renderer. A gl-enabled context cannot
 * be presented with sn_gfx_contextPresentSolid().
 */
typedef struct {
    snUInt16 width;     // context width
    snUInt16 height;    // context height
    const char* title;  // context title (window title)
    snBool enable_gl;   // context will be used by the gl renderer
} snPALGraphicsContextNewParams;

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
 * @return An snError indicating the success or failure of the operation.
 */
snError sn_gfx_contextNew(snPALGraphicsContext** ctx,
                          snPALGraphicsContextNewParams* opts);

/**
 * @brief Destroys the given graphics context.
 *
 * This function releases all resources associated with the specified
 * graphics context.
 *
 * @param ctx A pointer to the graphics context to be destroyed.
 */
void sn_gfx_contextDestroy(snPALGraphicsContext* ctx);

/**
 * @brief Displays the given graphics context.
 *
 * This function shows the specified graphics context, making it visible
 * for rendering operations.
 *
 * @param ctx A pointer to the graphics context to be displayed.
 * @return SN_OK on success, SN_ERR_PAL_GFX_CTX_SHOW on failure.
 */
snError sn_gfx_contextShow(snPALGraphicsContext* ctx);

/**
 * @brief Fills the context's window with a solid color and presents it.
 *
 * On Wayland a window is not mapped until a frame is presented, so this is
 * useful for contexts that do not render. It only works on contexts created
 * with `enable_gl` set to false.
 *
 * @param ctx A pointer to the graphics context.
 * @param red Red component.
 * @param green Green component.
 * @param blue Blue component.
 * @return SN_OK on success, SN_ERR_PAL_GFX_CTX_PRESENT on failure.
 */
snError sn_gfx_contextPresentSolid(snPALGraphicsContext* ctx, snUInt8 red,
                                   snUInt8 green, snUInt8 blue);

/**
 * @brief Retrieves the width and height of the given graphics context.
 *
 * This function obtains the dimensions of the specified graphics context and
 * stores them in the provided width and height pointers.
 *
 * @param ctx A pointer to the graphics context whose dimensions are to be
 * retrieved.
 * @param width A pointer to an integer where the width of the context will be
 * stored.
 * @param height A pointer to an integer where the height of the context will be
 * stored.
 * @return An error code of type snError indicating the success or failure of
 * the operation.
 */
snError sn_gfx_contextGetSize(snPALGraphicsContext* ctx, snInt32* width,
                              snInt32* height);

#endif  // SN_PAL_GFX_H
