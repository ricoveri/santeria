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

// clang-format off
#include "aperture/error.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal.h"
#include "pal_internal.h"
// clang-format on

// apGfxCtx structure implementation
typedef struct apGfxCtx {
    SDL_Window *window;  // SDL window
} apGfxCtx;

// ---------------------------------------------------------
apError ap_pal_gfxCtxNew(apGfxCtx **ctx, apGfxCtxOpts *opts) {
    apGfxCtx *new_ctx;  // new graphics context

    // check for NULL pointers
    if (ctx == NULL) {
        AP_RETURN_ERR(AP_ERR_PAL_GFX_CTX_NEW,
                      "PAL: Attempted to create a graphics context with a NULL "
                      "pointer");
    }

    // check for NULL options
    if (opts == NULL) {
        AP_RETURN_ERR(AP_ERR_PAL_GFX_CTX_NEW,
                      "PAL: Attempted to create a graphics context with NULL "
                      "options");
    }

    // check if PAL was initialized
    if (!ap_pal_wasInit()) {
        AP_RETURN_ERR(AP_ERR_PAL_GFX_CTX_NEW,
                      "PAL: Attempted to create a graphics context before PAL "
                      "was initialized");
    }

    // allocate memory for the new context
    ap_mem_malloc(apPalMemAllocator, (void **)&new_ctx, sizeof(apGfxCtx));

    // check for allocation errors
    if (new_ctx == NULL) {
        *ctx = NULL;
        AP_RETURN_ERR(AP_ERR_PAL_GFX_CTX_NEW,
                      "PAL: Failed to allocate memory for the graphics : %s",
                      ap_err_getLastError());
    }

    // zero out the memory
    AP_MEM_ZERO(new_ctx, apGfxCtx);

    // FIXME: SDL_WINDOW_VULKAN requires linking to the vulkan driver
    // see: https://wiki.libsdl.org/SDL2/SDL_CreateWindow
    // create window
    // CONSIDER: using SDL_CreateWindowWithProperties:
    // https://wiki.libsdl.org/SDL3/SDL_CreateWindowWithProperties
    new_ctx->window = SDL_CreateWindow(opts->title, opts->width, opts->height,
                                       SDL_WINDOW_HIDDEN);

    if (!new_ctx->window) {
        ap_mem_free(apPalMemAllocator, new_ctx);  // free the context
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
apError ap_pal_gfxCtxDestroy(apGfxCtx *ctx) {
    // check for NULL pointers
    if (ctx == NULL) {
        AP_RETURN_ERR(AP_ERR_PAL_GFX_CTX_DESTROY,
                      "PAL: Attempted to destroy a NULL graphics context");
    }

    // check if PAL was initialized
    if (!ap_pal_wasInit()) {
        AP_RETURN_ERR(AP_ERR_PAL_GFX_CTX_DESTROY,
                      "PAL: Attempted to destroy a graphics context before PAL "
                      "was initialized");
    }

    // destroy the window and the renderer
    if (ctx->window) {
        SDL_DestroyWindow(ctx->window);
    }

    // free the context
    ap_mem_free(apPalMemAllocator, ctx);  // free the context
    return AP_OK;
}

// ---------------------------------------------------------
apError ap_pal_gfxCtxShow(apGfxCtx *ctx) {
    // check for NULL pointers
    if (ctx == NULL) {
        AP_RETURN_ERR(AP_ERR_PAL_GFX_CTX_SHOW,
                      "PAL: Attempted to show a NULL graphics context");
    }

    // check if PAL was initialized
    if (!ap_pal_wasInit()) {
        AP_RETURN_ERR(AP_ERR_PAL_GFX_CTX_SHOW,
                      "PAL: Attempted to show a graphics context before PAL "
                      "was initialized");
    }

    // show the window
    if (ctx->window) {
        SDL_ShowWindow(ctx->window);
    }

    return AP_OK;
}
