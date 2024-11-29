#include <SDL.h>

#include "aperture/pal/pal.h"
#include "aperture/types.h"

// FIXME: insert license
// FIXME: doc me

static apBool apPalInit = false;

#define AP_SDL_SUBSYS (SDL_INIT_VIDEO)

// Initialize the platform abstraction layer.
apResult ap_pal_init(void) {
    // FIXME: add other subsystems in time
    if (!SDL_Init(AP_SDL_SUBSYS)) {
        apPalInit = true;
        return AP_OK;
    }

    return AP_ERR_PAL_INIT;
}

// Shutdown the platform abstraction layer.
void ap_pal_shutDown(void) {
    if (apPalInit) {
        SDL_Quit();
        apPalInit = false;
    }
}

// Poll events.
apResult ap_pal_pollEvents(void) {
    SDL_Event evt;

    if (!apPalInit) {
        return AP_ERR_PAL_INIT;
    }

    while (SDL_PollEvent(&evt)) {
        switch (evt.type) {
            case SDL_QUIT:
                return AP_PAL_QUIT;
            default:
                break;
        }
    }
    return AP_OK;
}
