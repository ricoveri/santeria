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
 * pal_gfx.c
 * ---------------
 * PAL: Graphics context management
 */

#include <SDL3/SDL.h>

// clang-format off
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal_core.h"
#include "aperture/pal/pal_gfx.h"
#include "pal_internal.h"
// clang-format on

#ifndef APERTURE_PAL_ENABLE_WINDOW_RESIZE
#define AP_SDL_WINDOW_FLAGS (SDL_WINDOW_HIDDEN | SDL_WINDOW_VULKAN)
#else  // APERTURE_PAL_ENABLE_WINDOW_RESIZE
#define AP_SDL_WINDOW_FLAGS \
    (SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_VULKAN)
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
static apMemoryAllocator *g_gfx_malloc = NULL;

// ---------------------------------------------------------
void ap_pal_gfxSetMemoryAllocator(apMemoryAllocator *allocator) {
    g_gfx_malloc = allocator;
}

// ---------------------------------------------------------
apError ap_pal_gfxCtxNew(apGfxCtx **ctx, apGfxCtxOpts *opts) {
    apGfxCtx *new_ctx;  // new graphics context

    // Sanity checks
    AP_ASSERT(ctx != NULL);
    AP_ASSERT(opts != NULL);
    AP_ASSERT(ap_pal_wasInit());
    AP_ASSERT(g_gfx_malloc != NULL);

    // allocate memory for the new context
    ap_mem_malloc(g_gfx_malloc, (void **)&new_ctx, sizeof(apGfxCtx));

    // check for allocation errors
    if (new_ctx == NULL) {
        *ctx = NULL;
        AP_RETURN_ERR(AP_ERR_PAL_GFX_CTX_NEW,
                      "PAL: Failed to allocate memory for the graphics : %s",
                      ap_err_getLastError());
    }

    // zero out the memory
    AP_MEM_ZERO(new_ctx, sizeof(apGfxCtx));

    // create the SDL window
    new_ctx->window = SDL_CreateWindow(opts->title, opts->width, opts->height,
                                       AP_SDL_WINDOW_FLAGS);

    if (!new_ctx->window) {
        AP_MEM_FREE(g_gfx_malloc, new_ctx);  // free the context
        *ctx = NULL;
        AP_RETURN_ERR(AP_ERR_PAL_GFX_CTX_NEW,
                      "PAL: Failed to create SDL window: %s", SDL_GetError());
    }

    // assign new context to the pointer
    *ctx = new_ctx;

    // return results
    return AP_OK;
}

// ---------------------------------------------------------
void ap_pal_gfxCtxDestroy(apGfxCtx *ctx) {
    AP_LOG_DEBUG("PAL: Destroying graphics context ...");

    // destroy the window and the renderer
    if (ctx && ctx->window) {
        SDL_DestroyWindow(ctx->window);
        AP_LOG_DEBUG("PAL: SDL window destroyed ...");
    }

    // free the context
    AP_MEM_FREE(g_gfx_malloc, ctx);  // free the context

    // reset global variables
    g_gfx_malloc = NULL;  // reset the memory allocator
}

// ---------------------------------------------------------
void ap_pal_gfxCtxShow(apGfxCtx *ctx) {
    // sanity checks
    AP_ASSERT(ctx != NULL);
    AP_ASSERT(ap_pal_wasInit());

    // show the window
    if (ctx->window) {
        SDL_ShowWindow(ctx->window);
    }
}

// ---------------------------------------------------------
apError ap_pal_gfxGetCtxSize(apGfxCtx *ctx, apInt32 *width, apInt32 *height) {
    // sanity checks
    AP_ASSERT(ap_pal_wasInit());
    AP_ASSERT(ctx != NULL);
    AP_ASSERT(width != NULL);
    AP_ASSERT(height != NULL);

    // get the window size
    if (SDL_GetWindowSizeInPixels(ctx->window, width, height) != 0) {
        AP_RETURN_ERR(AP_ERR_PAL_GFX_GET_CTX_SIZE,
                      "PAL: failed to get window size: %s", SDL_GetError());
    }

    return AP_OK;
}
