/*
 * ex_window.c
 * ---------------
 * Example of creating a graphics context using the PAL.
 */

#include <stdio.h>

#include "aperture/error.h"
#include "aperture/gl/gl.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal.h"
#include "aperture/pal/pal_core.h"
#include "aperture/types.h"

#define GCTX_WIDTH 640               // window width
#define GCTX_HEIGHT 480              // window height
#define GCTX_TITLE "Example Window"  // window title

static apGfxCtx *ctx = NULL;  // graphics context
static apMemoryAllocator *allocator = NULL;

// ---------------------------------------------------------
static void shutDown(apError err) {
    // Destroy the renderer
    ap_gl_shutDown();

    // Destroy the graphics context.
    ap_pal_gfxCtxDestroy(ctx);

    // Shutdown the platform abstraction layer.
    ap_pal_shutDown();

    // Destroy the memory allocator.
    if (allocator != NULL) {
        ap_mem_allocDestroy(allocator);
    }

    // Print the error message.
    if (err != AP_OK) {
        printf("Error: %s\n", ap_err_getLastError());
    }
}

// ---------------------------------------------------------
int main(void) {
    apError err;  // err
    apPALEvent event;

    // Initialize the memory allocator.
    err = ap_mem_allocNew(&allocator, AP_MALLOC_STDC);
    if (err != AP_OK) {
        return -1;
    }

    // Initialize the platform abstraction layer.
    err = ap_pal_init(&(apPALInitParams){.core_allocator = allocator,
                                         .gfx_allocator = allocator});
    if (err != AP_OK) {
        shutDown(err);
        return -1;
    }

    // Initialize the renderer
    err = ap_gl_init(&(apGLInitParams){.allocator = allocator});
    if (err != AP_OK) {
        shutDown(err);
        return -1;
    }

    // Poll events (this is mostly for input).
    while (true) {
        ap_pal_pollEvents(&event);
        if (event == AP_PAL_EVT_QUIT) {
            break;
        }

        // render a triangle
        // FIXME: could be like this
        // ap_gl_begin();
        // ap_gl_vertex2f(-0.5f, -0.5f);
        // ap_gl_vertex2f(0.5f, -0.5f);
        // ap_gl_vertex2f(0.0f, 0.5f);
        // ap_gl_end();

        // or like this
        // ap_gl_drawTriangle(-0.5F, -0.5F, 0.5F, -0.5F, 0.0F, 0.5F);

        // Swap the buffers.
        // ap_gl_swap();
    }

    // Shutdown the platform abstraction layer.
    shutDown(err);

    // Return success.
    return 0;
}
