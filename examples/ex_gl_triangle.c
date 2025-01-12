/*
 * ex_window.c
 * ---------------
 * Example of creating a graphics context using the PAL.
 */

#include <stdio.h>

#include "santeria/error.h"
#include "santeria/gl/gl_core.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_gfx.h"

#define GCTX_WIDTH 800  // window width
#define GCTX_HEIGHT 600
#define GCTX_TITLE "Example Window"  // window title

static snPALGraphicsContext *ctx = NULL;  // graphics context
static snMemoryAllocator *allocator = NULL;

// ---------------------------------------------------------
static void shutDown(snError err) {
    // Destroy the renderer
    sn_gl_shutDown();

    // Destroy the graphics context.
    sn_gfx_contextDestroy(ctx);

    // Shutdown the platform abstraction layer.
    sn_pal_shutDown();

    // Destroy the memory allocator.
    if (allocator != NULL) {
        sn_mem_allocatorDestroy(allocator);
    }

    // Print the error message.
    if (err != SN_OK) {
        printf("Error: %s\n", sn_err_getLastError());
    }
}

// ---------------------------------------------------------
int main(void) {
    snError err;  // err
    snPALEvent event;

    // Initialize the memory allocator.
    err = sn_mem_allocatorNew(&allocator, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        return -1;
    }

    // Initialize the platform abstraction layer.
    err = sn_pal_init(&(snPALInitParams){.core_allocator = allocator,
                                         .gfx_allocator = allocator});
    if (err != SN_OK) {
        shutDown(err);
        return -1;
    }

    // Initialize the renderer
    err = sn_gl_init(&(snGLInitParams){.allocator = allocator});
    if (err != SN_OK) {
        shutDown(err);
        return -1;
    }

    // Poll events (this is mostly for input).
    while (true) {
        sn_pal_pollEvents(&event);
        if (event == SN_PAL_EVT_QUIT) {
            break;
        }

        // render a triangle
        // FIXME: at the moment of writing this, the triangle is
        // being rendered within the Vulkan graphics pipeline.
        // There's much work left to do here, but this is a good
        // starting point.
        // In any case, we need to render a frame here.
        sn_gl_renderOneFrame();
    }

    // Shutdown the platform abstraction layer.
    shutDown(err);

    // Return success.
    return 0;
}
