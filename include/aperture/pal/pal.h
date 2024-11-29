#ifndef AP_PAL_H
#define AP_PAL_H

// FIXME: doc me
// FIXME: insert license

#include "aperture/prereqs.h"
#include "aperture/types.h"

/////////////////////
// Core functionality
/////////////////////

// Initialize the platform abstraction layer.
apResult ap_pal_init(void);

// Shutdown the platform abstraction layer.
void ap_pal_shutDown(void);

/////////////////////
// Graphics functionality
/////////////////////

// FIXME: why this syntax?
typedef struct ap_gfx_ctx apGfxCtx;

typedef struct {
    apUInt8 red;
    apUInt8 green;
    apUInt8 blue;
} apColor;

typedef struct {
    apUInt16 width;
    apUInt16 height;
    const char *title;
} apGfxCtxOpts;

// Create a graphics context.
apResult ap_pal_gfxCtxNew(apGfxCtx **ctx, apGfxCtxOpts *opts);

// Destroy a graphics context.
apResult ap_pal_gfxCtxDestroy(apGfxCtx *ctx);

// Set clear color for the graphics context.
apResult ap_gfx_gfxCtxClear(apGfxCtx *ctx, apColor *color);

// Display the graphics context.
apResult ap_pal_gfxCtxDisplay(apGfxCtx *ctx);

apResult ap_pal_pollEvents(void);
apResult ap_pal_gfxCtxShow(apGfxCtx *ctx);

#endif  // AP_PAL_H
