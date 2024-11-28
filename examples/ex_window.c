#include <stddef.h>

// FIXME: doc me
// FIXME: insert license

#include "aperture/pal/pal.h"

#define WINDOW_WIDTH 640
#define WINDOW_HEIGHT 480

#define COLOR_ALICE_BLUE_R 0xF0
#define COLOR_ALICE_BLUE_G 0xF8
#define COLOR_ALICE_BLUE_B 0xFF

int main(void) {
    apGfxCtx *ctx = NULL;

    // Initialize the platform abstraction layer.
    ap_pal_init();

    // Create a graphics context.
    ap_pal_gfxCtxNew(&ctx, &(apGfxCtxOpts){.width = WINDOW_WIDTH,
                                           .height = WINDOW_HEIGHT,
                                           .title = "Hello, world!"});

    // Show the window.
    ap_pal_gfxCtxDisplay(ctx);

    ap_pal_shutDown();
    return 0;
}
