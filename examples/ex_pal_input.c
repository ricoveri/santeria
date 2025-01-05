/*
 * ex_input.c
 * ---------------
 * Example of handling input using the PAL.
 */

#include <stdio.h>

#include "aperture/error.h"
#include "aperture/limits.h"
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal_core.h"
#include "aperture/pal/pal_gfx.h"
#include "aperture/pal/pal_input.h"

#define GCTX_WIDTH 640       // window width
#define GCTX_HEIGHT 480      // window height
#define GCTX_TITLE __FILE__  // window title

static apGfxCtx *ctx = NULL;  // graphics context
static apMemoryAllocator *allocator = NULL;

// ---------------------------------------------------------
static void shutDown(void) {
    // Print the last error message.
    printf("err: %s\n", ap_err_getLastError());

    // Shutdown the input system.
    ap_input_shutDown();

    // Destroy the graphics context.
    ap_pal_gfxCtxDestroy(ctx);

    // Shutdown the platform abstraction layer.
    ap_pal_shutDown();

    // Destroy the memory allocator.
    if (allocator != NULL) {
        ap_mem_allocDestroy(allocator);
    }
}

// ---------------------------------------------------------
int main(void) {
    apError err;  // err

    // Initialize the memory allocator.
    err = ap_mem_allocNew(&allocator, AP_MALLOC_STDC);
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

    // Initialize the platform abstraction layer.
    err = ap_pal_init(&(apPALInitParams){.core_allocator = allocator,
                                         .gfx_allocator = allocator});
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
    ap_pal_gfxCtxShow(ctx);

    // Initialize the input system.
    err = ap_input_init(allocator);
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

#define EX_IN_ACTION_QUIT (AP_IN_ACTION_ID_MIN + 1)
#define EX_IN_ACTION_LOG (AP_IN_ACTION_ID_MIN + 2)

    // Register the input actions.
    // FIXME: implement this later down the road
    // Either the 'ESC' key or the 'X' key will trigger the quit action.
    // err = ap_input_registerAction(EX_IN_ACTION_QUIT, AP_IN_KEY_ESCAPE,
    //                               AP_IN_KEY_X);
    apInputContext *context = NULL;
    err = ap_input_contextNew(&context);
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

    // Bind the quit action to the 'ESC' key and the 'X' key.
    err = ap_input_bindAction(&(apInputBindActionParams){
        .action_id = EX_IN_ACTION_QUIT,
        .action_type = AP_IN_ACTION_TYPE_BUTTON,
        .action_triggers =
            (apInputActionTrigger[]){
                {.button = AP_IN_KEY_ESCAPE},
                {.button = AP_IN_KEY_X},
            },
        .num_action_triggers = 2,
        .context = context,
    });
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

    // Bind the log action to the 'F' key.
    err = ap_input_bindAction(&(apInputBindActionParams){
        .action_id = EX_IN_ACTION_LOG,
        .action_type = AP_IN_ACTION_TYPE_BUTTON,
        .action_triggers =
            (apInputActionTrigger[]){
                {.button = AP_IN_KEY_F},
            },
        .num_action_triggers = 1,
        .context = context,
    });
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

    // FIXME: doc me
    ap_input_setActiveContext(context);

    // Poll events (this is mostly for input).
    apPALEvent event;
    apBool quit = false;
    while (!quit) {
        ap_pal_pollEvents(&event);
        if (event == AP_PAL_EVT_QUIT) {
            break;
        }

        // check for key press events

        // check if the quit action is pressed
        apInputActionState state_quit = {0};
        ap_input_getActionState(context, EX_IN_ACTION_QUIT, &state_quit);
        quit = state_quit.button_pressed;

        // check if the log action is pressed
        apInputActionState state_log = {0};
        ap_input_getActionState(context, EX_IN_ACTION_LOG, &state_log);
        if (state_log.button_pressed) {
            AP_LOG_DEBUG(
                "PAL: input: log action pressed: congrats, you have paid "
                "respects!");
        }

        // fIXME: consider ap_input_isActionPressed() instead
    }

    // destroy the input context
    ap_input_contextDestroy(context);

    // Shutdown the platform abstraction layer.
    shutDown();

    // Return success.
    return 0;
}
