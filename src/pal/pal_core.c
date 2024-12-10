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

// clang-format off
#include "aperture/pal/pal_core.h"
#include "pal_internal.h"
// clang-format on

static apBool g_pal_init = false;  // PAL initialization flag
static apBool g_pal_mallocIsInternal =
    false;  // this indicates if the memory allocator was created internally
apMemoryAllocator *g_pal_malloc = NULL;  // memory allocator

// ---------------------------------------------------------
// FIXME: refactor me to use a params struct as in other subsystems
// FIXME: mem_allocator is non optional
apError ap_pal_init(apMemoryAllocator *mem_allocator) {
    apError err;

    // if PAL has already been initialized, return an error
    if (g_pal_init) {
        AP_RETURN_ERR(AP_ERR_PAL_INIT, "PAL: subsystem already initialized");
    }

    // set up memory allocator
    if (mem_allocator == NULL) {
        // create default memory allocator if none is provided
        err = ap_mem_allocNew(&g_pal_malloc, AP_MALLOC_STDC);
        if (err != AP_OK) {
            AP_RETURN_ERR(AP_ERR_PAL_INIT,
                          "PAL: failed to create memory allocator: %s",
                          ap_err_getLastError());
        }
        g_pal_mallocIsInternal = true;  // set internal memory allocator flag
    } else {
        g_pal_malloc = mem_allocator;
    }

    // initialize SDL subsystems
    if (SDL_Init(SDL_INIT_VIDEO)) {
        g_pal_init = true;
        return AP_OK;
    }

    AP_RETURN_ERR(AP_ERR_PAL_INIT, "PAL: failed to initialize SDL: %s",
                  SDL_GetError());
}

// ---------------------------------------------------------
apBool ap_pal_wasInit(void) { return g_pal_init; }

// ---------------------------------------------------------
apError ap_pal_shutDown(void) {
    // if PAL has been initialized, shut down SDL subsystems
    if (g_pal_init) {
        SDL_Quit();          // shut down SDL subsystems
        g_pal_init = false;  // reset PAL initialization flag

        // dispose of memory allocator if it was created internally
        if (g_pal_malloc && g_pal_mallocIsInternal) {
            ap_mem_allocDestroy(g_pal_malloc);
            g_pal_malloc = NULL;  // reset memory allocator
            g_pal_mallocIsInternal =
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
    if (!g_pal_init) {
        AP_RETURN_ERR(
            AP_ERR_PAL_POLL_EVENTS,
            "PAL: Attempted to poll events before PAL was initialized");
    }

    // poll SDL events
    while (SDL_PollEvent(&sdl_evt)) {
        switch (sdl_evt.type) {
            case SDL_EVENT_QUIT:
                *event = AP_PAL_EVT_QUIT;
                return AP_OK;
            default:
                break;
        }
    }

    *event = AP_PAL_EVT_NONE;
    return AP_OK;
}
