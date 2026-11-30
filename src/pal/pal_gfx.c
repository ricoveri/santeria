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
 * pal_gfx.c
 * ---------------
 * PAL: Graphics context management
 */

#include <SDL3/SDL.h>

// clang-format off
#include "santeria/log.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_gfx.h"
#include "pal_internal.h"
// clang-format on

#ifndef SANTERIA_PAL_ENABLE_WINDOW_RESIZE
#define SN_SDL_WINDOW_FLAGS (SDL_WINDOW_HIDDEN)
#else  // SANTERIA_PAL_ENABLE_WINDOW_RESIZE
#define SN_SDL_WINDOW_FLAGS (SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE)
#endif

/**
 * @var g_gfx_malloc
 * @brief Global pointer to the graphics memory allocator.
 *
 * This static variable holds a pointer to the memory allocator used for
 * graphics-related allocations. It is initialized to NULL and should be
 * set to a valid allocator before any graphics memory allocations are
 * performed.
 */
static snMemoryAllocator* g_gfx_malloc = NULL;

// ---------------------------------------------------------
void sn_gfx_setMemoryAllocator(snMemoryAllocator* allocator) {
    g_gfx_malloc = allocator;
}

// ---------------------------------------------------------
snError sn_gfx_contextNew(snPALGraphicsContext** ctx,
                          snPALGraphicsContextNewParams* opts) {
    snPALGraphicsContext* new_ctx;  // new graphics context

    // Sanity checks
    SN_ASSERT(ctx != NULL);
    SN_ASSERT(opts != NULL);
    SN_ASSERT(sn_pal_wasInit());
    SN_ASSERT(g_gfx_malloc != NULL);

    // allocate memory for the new context
    sn_mem_malloc(g_gfx_malloc, (void**)&new_ctx, sizeof(snPALGraphicsContext));

    // check for allocation errors
    if (new_ctx == NULL) {
        *ctx = NULL;
        SN_RETURN_ERR(SN_ERR_PAL_GFX_CTX_NEW,
                      "PAL: Failed to allocate memory for the graphics : %s",
                      sn_err_getLastError());
    }

    // zero out the memory
    SN_MEM_ZERO(new_ctx, sizeof(snPALGraphicsContext));

    // create the SDL window
    SDL_WindowFlags flags = SN_SDL_WINDOW_FLAGS;
    if (opts->enable_gl) {
        flags |= SDL_WINDOW_VULKAN;
    }
    new_ctx->window =
        SDL_CreateWindow(opts->title, opts->width, opts->height, flags);

    if (!new_ctx->window) {
        SN_MEM_FREE(g_gfx_malloc, new_ctx);  // free the context
        *ctx = NULL;
        SN_RETURN_ERR(SN_ERR_PAL_GFX_CTX_NEW,
                      "PAL: Failed to create SDL window: %s", SDL_GetError());
    }

    // assign new context to the pointer
    *ctx = new_ctx;

    // return results
    return SN_OK;
}

// ---------------------------------------------------------
void sn_gfx_contextDestroy(snPALGraphicsContext* ctx) {
    SN_LOG_DEBUG("PAL: Destroying graphics context ...");

    // destroy the window and the renderer
    if (ctx && ctx->window) {
        SDL_DestroyWindow(ctx->window);
        SN_LOG_DEBUG("PAL: SDL window destroyed ...");
    }

    // free the context
    SN_MEM_FREE(g_gfx_malloc, ctx);  // free the context

    // reset global variables
    g_gfx_malloc = NULL;  // reset the memory allocator
}

// ---------------------------------------------------------
snError sn_gfx_contextShow(snPALGraphicsContext* ctx) {
    // sanity checks
    SN_ASSERT(ctx != NULL);
    SN_ASSERT(sn_pal_wasInit());
    SN_ASSERT(ctx->window != NULL);

    // show the window
    if (!SDL_ShowWindow(ctx->window)) {
        SN_RETURN_ERR(SN_ERR_PAL_GFX_CTX_SHOW,
                      "PAL: failed to show SDL window: %s", SDL_GetError());
    }
    return SN_OK;
}

// ---------------------------------------------------------
snError sn_gfx_contextPresentSolid(snPALGraphicsContext* ctx, snUInt8 red,
                                   snUInt8 green, snUInt8 blue) {
    // sanity checks
    SN_ASSERT(ctx != NULL);
    SN_ASSERT(sn_pal_wasInit());
    SN_ASSERT(ctx->window != NULL);

    // get the window surface (fails for gl-enabled windows)
    SDL_Surface* surface = SDL_GetWindowSurface(ctx->window);
    if (surface == NULL) {
        SN_RETURN_ERR(SN_ERR_PAL_GFX_CTX_PRESENT,
                      "PAL: failed to get window surface: %s", SDL_GetError());
    }

    // fill the surface and present it
    Uint32 color = SDL_MapSurfaceRGB(surface, red, green, blue);
    if (!SDL_FillSurfaceRect(surface, NULL, color) ||
        !SDL_UpdateWindowSurface(ctx->window)) {
        SN_RETURN_ERR(SN_ERR_PAL_GFX_CTX_PRESENT,
                      "PAL: failed to present window surface: %s",
                      SDL_GetError());
    }
    return SN_OK;
}

// ---------------------------------------------------------
snError sn_gfx_contextGetSize(snPALGraphicsContext* ctx, snInt32* width,
                              snInt32* height) {
    // sanity checks
    SN_ASSERT(sn_pal_wasInit());
    SN_ASSERT(ctx != NULL);
    SN_ASSERT(width != NULL);
    SN_ASSERT(height != NULL);

    // get the window size
    if (SDL_GetWindowSizeInPixels(ctx->window, width, height) != 0) {
        SN_RETURN_ERR(SN_ERR_PAL_GFX_GET_CTX_SIZE,
                      "PAL: failed to get window size: %s", SDL_GetError());
    }

    return SN_OK;
}
