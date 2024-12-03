/*
 * ex_window.c
 * ---------------
 * Example of creating a graphics context using the PAL.
 */

#include <stdio.h>

#include "aperture/error.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal.h"
#include "aperture/types.h"

#define GCTX_WIDTH 640               // window width
#define GCTX_HEIGHT 480              // window height
#define GCTX_TITLE "Example Window"  // window title

static apGfxCtx *ctx = NULL;  // graphics context

// ---------------------------------------------------------
static void shutDown(void) {
    // Print the last error message.
    printf("err: %s\n", ap_err_getLastError());

    // Destroy the graphics context.
    if (ctx != NULL) {
        ap_pal_gfxCtxDestroy(ctx);
    }

    // Shutdown the platform abstraction layer.
    ap_pal_shutDown();
}

// ---------------------------------------------------------
int main(void) {
    apError err;  // err
    apPALEvent event;

    // Initialize the platform abstraction layer.
    err = ap_pal_init(NULL);
    if (err != AP_OK) {
        shutDown();
        return -1;
    }
    // Create a graphics context.
    err = ap_pal_gfxCtxNew(&ctx, &(apGfxCtxOpts){.width = GCTX_WIDTH,
                                                 .height = GCTX_HEIGHT,
                                                 .title = GCTX_TITLE});
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

    // Show the window.
    err = ap_pal_gfxCtxShow(ctx);
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

    // Poll events (this is mostly for input).
    while (true) {
        err = ap_pal_pollEvents(&event);
        if (event == AP_PAL_EVT_QUIT || err != AP_OK) {
            break;
        }
    }

    // Shutdown the platform abstraction layer.
    shutDown();

    // Return success.
    return 0;
}
