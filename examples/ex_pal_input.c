/*
 * ex_input.c
 * ---------------
 * Example of handling input using the PAL.
 */

#include <stdio.h>

#include "aperture/error.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal_core.h"
#include "aperture/pal/pal_input.h"

static apMemoryAllocator *allocator = NULL;

// ---------------------------------------------------------
static void shutDown(void) {
    // Print the last error message.
    printf("err: %s\n", ap_err_getLastError());

    // Shutdown the input system.
    ap_input_shutDown();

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

    // Initialize the input system.
    err = ap_input_init(allocator);
    if (err != AP_OK) {
        shutDown();
        return -1;
    }

#define EX_IN_ACTION_QUIT (AP_IN_ACTION_ID_MIN + 1)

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
    err = ap_input_bindAction(&(apInputBindActionParams){
        .id = EX_IN_ACTION_QUIT,
        .type = AP_IN_ACTION_TYPE_BUTTON,
        .triggers =
            (apInputActionTrigger[]){
                {.button = AP_IN_KEY_ESCAPE},
                {.button = AP_IN_KEY_X},
            },
        .num_triggers = 2,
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

        // check for key press
        apInputActionStatus status = {0};
        ap_input_getActionStatus(context, EX_IN_ACTION_QUIT, &status);
        quit = status.button_pressed;
        // fIXME: consider ap_input_isActionPressed() instead
    }

    // destroy the input context
    ap_input_contextDestroy(context);

    // Shutdown the platform abstraction layer.
    shutDown();

    // Return success.
    return 0;
}
