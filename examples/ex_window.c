/*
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

// FIXME: doc me
// FIXME: insert license

#include "aperture/pal/pal.h"
#include "aperture/types.h"

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480

int main(void) {
    apGfxCtx *ctx = NULL;
    apResult result;

    // Initialize the platform abstraction layer.
    if (ap_pal_init() == AP_OK) {
        // Create a graphics context.
        result =
            ap_pal_gfxCtxNew(&ctx, &(apGfxCtxOpts){.width = WINDOW_WIDTH,
                                                   .height = WINDOW_HEIGHT,
                                                   .title = "Hello, world!"});
        if (result != AP_OK) {
            return -1;
        }

        // Show the window.
        ap_pal_gfxCtxShow(ctx);

        while (true) {
            if (ap_pal_pollEvents() == AP_PAL_QUIT) {
                break;
            }
        }

        if (ctx != NULL) {
            ap_pal_gfxCtxDestroy(ctx);
        }

        ap_pal_shutDown();
        return 0;
    }

    return -1;
}
