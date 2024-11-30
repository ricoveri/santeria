/*
 * Aperture - A simple game engine in C
 * (c) 2024+ Alejandro Ricoveri

 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

/*
 * pal_core.c
 * ---------------
 * PAL: Core functions
 */

#include <SDL.h>

#include "aperture/error.h"
#include "aperture/pal/pal.h"
#include "aperture/types.h"


static apBool apPalInit = false;  // PAL initialization flag

// FIXME: add other subsystems in time
#define AP_SDL_SUBSYS (SDL_INIT_VIDEO)  // SDL subsystems to initialize

// ---------------------------------------------------------
apError ap_pal_init(void) {
    if (!SDL_Init(AP_SDL_SUBSYS)) {
        apPalInit = true;
        return AP_OK;
    }

    return AP_ERR_PAL_INIT;
}

// ---------------------------------------------------------
void ap_pal_shutDown(void) {
    if (apPalInit) {
        SDL_Quit();
        apPalInit = false;
    }
}

// ---------------------------------------------------------
apError ap_pal_pollEvents(void) {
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
