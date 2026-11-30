/*
 * ex_input.c
 * ---------------
 * Example of handling input using the PAL.
 */

#include <stdio.h>

#include "santeria/error.h"
#include "santeria/limits.h"
#include "santeria/log.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_gfx.h"
#include "santeria/pal/pal_input.h"

#define GCTX_WIDTH 640       // window width
#define GCTX_HEIGHT 480      // window height
#define GCTX_TITLE __FILE__  // window title

static snPALGraphicsContext* ctx = NULL;  // graphics context
static snMemoryAllocator* allocator = NULL;

// ---------------------------------------------------------
static void shutDown(void) {
    // Print the last error message.
    printf("err: %s\n", sn_err_getLastError());

    // Shutdown the input system.
    sn_input_shutDown();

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

    // Initialize the memory allocator.
    err = sn_mem_allocatorNew(&allocator, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        shutDown();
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

    // Initialize the input system.
    err = sn_input_init(allocator);
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    SN_LOG_INFO("Hello, press 'ESC' or 'X' to quit, or 'F' to pay respects");

#define EX_IN_ACTION_QUIT (SN_IN_ACTION_ID_MIN + 1)
#define EX_IN_ACTION_LOG (SN_IN_ACTION_ID_MIN + 2)

    // Register the input actions.
    snInputContext* context = NULL;
    err = sn_input_contextNew(&context);
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    // Bind the quit action to the 'ESC' key and the 'X' key.
    err = sn_input_bindAction(&(snInputBindActionParams){
        .action_id = EX_IN_ACTION_QUIT,
        .action_type = SN_IN_ACTION_TYPE_BUTTON,
        .action_triggers =
            (snInputActionTrigger[]){
                {.button = SN_IN_KEY_ESCAPE},
                {.button = SN_IN_KEY_X},
            },
        .num_action_triggers = 2,
        .context = context,
    });
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    // Bind the log action to the 'F' key.
    err = sn_input_bindAction(&(snInputBindActionParams){
        .action_id = EX_IN_ACTION_LOG,
        .action_type = SN_IN_ACTION_TYPE_BUTTON,
        .action_triggers =
            (snInputActionTrigger[]){
                {.button = SN_IN_KEY_F},
            },
        .num_action_triggers = 1,
        .context = context,
    });
    if (err != SN_OK) {
        shutDown();
        return -1;
    }

    // set the active context
    // this will allow the input system to process input events
    // and update the action states accordingly
    sn_input_setActiveContext(context);

    // Poll events (this is mostly for input).
    snPALEvent event;
    snBool quit = false;
    while (!quit) {
        sn_pal_pollEvents(&event);
        if (event == SN_PAL_EVT_QUIT) {
            break;
        }

        // check for key press events
        // --------------------------

        // check if the quit action is pressed
        snInputActionState state_quit = {0};
        sn_input_getActionState(context, EX_IN_ACTION_QUIT, &state_quit);
        quit = state_quit.button_pressed;

        // check if the log action is pressed
        snInputActionState state_log = {0};
        sn_input_getActionState(context, EX_IN_ACTION_LOG, &state_log);
        if (state_log.button_pressed) {
            SN_LOG_DEBUG(
                "PAL: input: log action pressed: congrats, you have paid "
                "respects!");
        }
    }

    // destroy the input context
    sn_input_contextDestroy(context);

    // Shutdown the platform abstraction layer.
    shutDown();

    // Return success.
    return 0;
}
