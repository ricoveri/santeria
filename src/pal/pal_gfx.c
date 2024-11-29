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

#include <SDL.h>
#include <SDL_render.h>
#include <SDL_video.h>

#include "aperture/pal/pal.h"
#include "aperture/types.h"

#define AP_SDL_WINDOW_FLAGS SDL_WINDOW_HIDDEN       // SDL Window flags
#define AP_SDL_WINDOW_POX_X SDL_WINDOWPOS_CENTERED  // SDL Window position X
#define AP_SDL_WINDOW_POX_Y SDL_WINDOWPOS_CENTERED  // SDL Window position Y

#define AP_SDL_RENDERER_FLAGS SDL_RENDERER_ACCELERATED  // SDL Renderer flags

// apGfxCtx structure implementation
struct ap_gfx_ctx {
    SDL_Window *window;      // SDL window
    SDL_Renderer *renderer;  // SDL renderer
};

// ---------------------------------------------------------
apResult ap_pal_gfxCtxNew(apGfxCtx **ctx, apGfxCtxOpts *opts) {
    // FIXME: replace me with a proper allocator
    apGfxCtx *new_ctx = malloc(sizeof(apGfxCtx));

    // check for allocation errors
    if (new_ctx == NULL) {
        *ctx = NULL;
        return AP_ERR_PAL_GFX_CTX_NEW;
    }

    // FIXME: replace me with macro?
    // zero out the memory
    memset((void *)new_ctx, 0, sizeof(apGfxCtx));

    // FIXME: SDL_WINDOW_VULKAN requires linking to the vulkan driver
    // see: https://wiki.libsdl.org/SDL2/SDL_CreateWindow
    // create window
    new_ctx->window =
        SDL_CreateWindow(opts->title, AP_SDL_WINDOW_POX_X, AP_SDL_WINDOW_POX_Y,
                         opts->width, opts->height, AP_SDL_WINDOW_FLAGS);

    // FIXME: replace with proper error handling
    if (!new_ctx->window) {
        free(new_ctx);  // FIXME: replace me with a proper deallocator
        *ctx = NULL;
        return AP_ERR_PAL_GFX_CTX_NEW;
    }

    // set up SDL renderer
    new_ctx->renderer =
        SDL_CreateRenderer(new_ctx->window, -1, AP_SDL_RENDERER_FLAGS);
    if (!new_ctx->renderer) {
        free(new_ctx);  // FIXME: replace me with a proper deallocator
        *ctx = NULL;    // set the pointer to NULL
        return AP_ERR_PAL_GFX_CTX_NEW;  // return error
    }

    // assign new context to the pointer
    *ctx = new_ctx;

    // return results
    return AP_OK;
}

// ---------------------------------------------------------
apResult ap_pal_gfxCtxDestroy(apGfxCtx *ctx) {
    if (ctx == NULL) {
        return AP_ERR_PAL_GFX_CTX_DESTROY;
    }

    // destroy the window and the renderer
    SDL_DestroyWindow(ctx->window);
    SDL_DestroyRenderer(ctx->renderer);

    free(ctx);  // free the context
    return AP_OK;
}

// ---------------------------------------------------------
apResult ap_pal_gfxCtxShow(apGfxCtx *ctx) {
    SDL_ShowWindow(ctx->window);
    return AP_OK;
}
