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
    AP_GfxCtx *ctx = NULL;

    // Initialize the platform abstraction layer.
    ap_pal_init();

    // Create a graphics context.
    ap_gfx_ctx_create(&ctx, WINDOW_WIDTH, WINDOW_HEIGHT, "Example Window");

    // Set clear color to Alice Blue.
    ap_gfx_clear(ctx, COLOR_ALICE_BLUE_R, COLOR_ALICE_BLUE_G,
                 COLOR_ALICE_BLUE_B);

    ap_pal_shutdown();
    return 0;
}
