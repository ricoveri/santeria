#include <SDL.h>

#include "aperture/pal/pal.h"
#include "aperture/types.h"

typedef struct AP_GfxCtx {
    SDL_Window *window;
} AP_GfxCtx;

// FIXME: doc me
// FIXME: implement me
// FIXME: insert license

AP_Result ap_gfx_ctx_create(AP_GfxCtx **ctx, AP_UInt16 width, AP_UInt16 height,
                            const char *title) {
    // AP_GfxCtx *new_ctx = malloc(sizeof(AP_GfxCtx));
    // if (new_ctx == NULL) {
    //     return AP_RESULT_ERROR;
    // }
    return AP_OK;
}

AP_Result ap_gfx_ctx_destroy(AP_GfxCtx *ctx) {
    // free(ctx);
    return AP_OK;
}

AP_Result ap_gfx_clear(AP_GfxCtx *ctx, AP_UInt8 red, AP_UInt8 green,
                       AP_UInt8 blue) {
    // SDL_SetRenderDrawColor(ctx->renderer, red, green, blue, 255);
    // SDL_RenderClear(ctx->renderer);
    // SDL_RenderPresent(ctx->renderer);
    return AP_OK;
}
