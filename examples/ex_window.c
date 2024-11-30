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
 * ex_window.c
 * ---------------
 * Example of creating a graphics context using the PAL.
 */

#include "aperture/error.h"
#include "aperture/pal/pal.h"
#include "aperture/types.h"


#define GCTX_WIDTH 640               // window width
#define GCTX_HEIGHT 480              // window height
#define GCTX_TITLE "Example Window"  // window title

static apGfxCtx *ctx = NULL;  // graphics context

// ---------------------------------------------------------
static void shutDown(void) {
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

    // Initialize the platform abstraction layer.
    err = ap_pal_init();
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
        if (ap_pal_pollEvents() == AP_PAL_QUIT) {
            break;
        }
    }

    // Shutdown the platform abstraction layer.
    shutDown();

    // Return success.
    return 0;
}
