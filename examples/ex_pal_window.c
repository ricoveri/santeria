/*
 * ex_pal_window.c
 * ---------------
 * Example of creating a graphics context using the PAL.
 */

#include <stdio.h>

#include "santeria/error.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_gfx.h"

#define GCTX_WIDTH 640               // window width
#define GCTX_HEIGHT 480              // window height
#define GCTX_TITLE "Example Window"  // window title

static snPALGraphicsContext* ctx = NULL;  // graphics context
static snMemoryAllocator* allocator = NULL;

// ---------------------------------------------------------
static void shutDown(void) {
    // Print the last error message.
    printf("err: %s\n", sn_err_getLastError());

    // Destroy the graphics context.
    sn_gfx_contextDestroy(ctx);

    // Shutdown the platform abstraction layer.
    sn_pal_shutDown();

    // Destroy the memory allocator.
    if (allocator != NULL) {
        sn_mem_allocatorDestroy(allocator);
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
        shutDown();
        return -1;
    }
    // Create a graphics context.
    err = sn_gfx_contextNew(
        &ctx,
        &(snPALGraphicsContextNewParams){
            .width = GCTX_WIDTH, .height = GCTX_HEIGHT, .title = GCTX_TITLE});
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    // Show the window.
    err = sn_gfx_contextShow(ctx);
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    // Present a frame (on Wayland the window is not mapped until then).
    err = sn_gfx_contextPresentSolid(ctx, 32, 32, 48);
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    // Poll events (this is mostly for input).
    while (true) {
        sn_pal_pollEvents(&event);
        if (event == SN_PAL_EVT_QUIT) {
            break;
        }
    }

    // Shutdown the platform abstraction layer.
    shutDown();

    // Return success.
    return 0;
}
