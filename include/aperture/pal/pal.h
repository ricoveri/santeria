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
AP_Result ap_pal_init(void);

// Shutdown the platform abstraction layer.
void ap_pal_shutdown(void);

/////////////////////
// Graphics functionality
/////////////////////

// FIXME: why this syntax?
typedef struct AP_GfxCtx AP_GfxCtx;

// Create a graphics context.
AP_Result ap_gfx_ctx_create(AP_GfxCtx **ctx, AP_UInt16 width, AP_UInt16 height,
                            const char *title);

// Destroy a graphics context.
AP_Result ap_gfx_ctx_destroy(AP_GfxCtx *ctx);

// Set clear color for the graphics context.
AP_Result ap_gfx_clear(AP_GfxCtx *ctx, AP_UInt8 red, AP_UInt8 green,
                       AP_UInt8 blue);

#endif  // AP_PAL_H
