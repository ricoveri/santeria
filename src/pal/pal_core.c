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
#include "aperture/memory/memory.h"
#include "aperture/pal/pal.h"
#include "aperture/types.h"
#include "pal_internal.h"

static apBool apPalInit = false;  // PAL initialization flag
static apBool apPalMemAllocatorIsInternal =
    false;  // this indicates if the memory allocator was created internally
apMemoryAllocator *apPalMemAllocator = NULL;  // memory allocator

// FIXME: add other subsystems in time
#define AP_SDL_SUBSYS (SDL_INIT_VIDEO)  // SDL subsystems to initialize

// ---------------------------------------------------------
apError ap_pal_init(apMemoryAllocator *mem_allocator) {
    apError err;

    // if PAL has already been initialized, return an error
    if (apPalInit) {
        AP_RETURN_ERR(AP_ERR_PAL_INIT, "PAL: subsystem already initialized");
    }

    // set up memory allocator
    if (mem_allocator == NULL) {
        // create default memory allocator if none is provided
        err = ap_mem_allocNew(&apPalMemAllocator, AP_MALLOC_STDC);
        if (err != AP_OK) {
            AP_RETURN_ERR(AP_ERR_PAL_INIT,
                          "PAL: failed to create memory allocator: %s",
                          ap_err_getLastError());
        }
        apPalMemAllocatorIsInternal =
            true;  // set internal memory allocator flag
    } else {
        apPalMemAllocator = mem_allocator;
    }

    // initialize SDL subsystems
    if (!SDL_Init(AP_SDL_SUBSYS)) {
        apPalInit = true;
        return AP_OK;
    }

    AP_RETURN_ERR(AP_ERR_PAL_INIT, "PAL: failed to initialize subsystems");
}

// ---------------------------------------------------------
apBool ap_pal_wasInit(void) { return apPalInit; }

// ---------------------------------------------------------
apError ap_pal_shutDown(void) {
    // if PAL has been initialized, shut down SDL subsystems
    if (apPalInit) {
        SDL_Quit();         // shut down SDL subsystems
        apPalInit = false;  // reset PAL initialization flag

        // dispose of memory allocator if it was created internally
        if (apPalMemAllocator && apPalMemAllocatorIsInternal) {
            ap_mem_allocDestroy(apPalMemAllocator);
            apPalMemAllocator = NULL;  // reset memory allocator
            apPalMemAllocatorIsInternal =
                false;  // reset internal memory allocator flag
        }

        return AP_OK;
    }

    // if PAL has not been initialized, return an error
    AP_RETURN_ERR(AP_ERR_PAL_SHUTDOWN, "PAL: subsystem not initialized");
}

// ---------------------------------------------------------
apError ap_pal_pollEvents(apPALEvent *event) {
    SDL_Event sdl_evt;

    // if PAL has not been initialized, return an error
    if (!apPalInit) {
        AP_RETURN_ERR(
            AP_ERR_PAL_POLL_EVENTS,
            "PAL: Attempted to poll events before PAL was initialized");
    }

    // poll SDL events
    while (SDL_PollEvent(&sdl_evt)) {
        switch (sdl_evt.type) {
            case SDL_QUIT:
                *event = AP_PAL_EVT_QUIT;
                return AP_OK;
            default:
                break;
        }
    }

    *event = AP_PAL_EVT_NONE;
    return AP_OK;
}
