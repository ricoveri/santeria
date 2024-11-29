#include <SDL.h>
#include <SDL_render.h>
#include <SDL_video.h>

#include "aperture/pal/pal.h"
#include "aperture/types.h"

// FIXME: doc me
// FIXME: implement me
// FIXME: insert license

#define AP_SDL_WINDOW_FLAGS SDL_WINDOW_HIDDEN
#define AP_SDL_WINDOW_POX_X SDL_WINDOWPOS_CENTERED
#define AP_SDL_WINDOW_POX_Y SDL_WINDOWPOS_CENTERED

#define AP_SDL_RENDERER_FLAGS SDL_RENDERER_ACCELERATED

struct ap_gfx_ctx {
    SDL_Window *window;
    SDL_Renderer *renderer;
};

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
        free(new_ctx);
        *ctx = NULL;
        return AP_ERR_PAL_GFX_CTX_NEW;
    }

    // set up SDL renderer
    new_ctx->renderer =
        SDL_CreateRenderer(new_ctx->window, -1, AP_SDL_RENDERER_FLAGS);
    if (!new_ctx->renderer) {
        free(new_ctx);
        *ctx = NULL;
        return AP_ERR_PAL_GFX_CTX_NEW;
    }

    // assign new context to the pointer
    *ctx = new_ctx;

    // return results
    return AP_OK;
}

apResult ap_pal_gfxCtxDestroy(apGfxCtx *ctx) {
    // FIXME: replace me with a proper deallocator
    if (ctx == NULL) {
        return AP_ERR_PAL_GFX_CTX_DESTROY;
    }

    // destroy the window and the renderer
    SDL_DestroyWindow(ctx->window);
    SDL_DestroyRenderer(ctx->renderer);

    free(ctx);
    return AP_OK;
}

apResult ap_pal_gfxCtxShow(apGfxCtx *ctx) {
    SDL_ShowWindow(ctx->window);
    return AP_OK;
}
