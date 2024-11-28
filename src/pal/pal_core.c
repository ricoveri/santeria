#include <SDL.h>

#include "aperture/pal/pal.h"
#include "aperture/types.h"

// FIXME: insert license
// FIXME: doc me

static apBool apPalInit = false;

#define AP_SDL_SUBSYS (SDL_INIT_AUDIO | SDL_INIT_VIDEO)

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
    if (apPalInit && SDL_WasInit(AP_SDL_SUBSYS)) {
        SDL_Quit();
        apPalInit = false;
    }
}
