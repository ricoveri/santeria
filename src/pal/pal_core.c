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

#include <SDL3/SDL.h>

// clang-format off
#include "aperture/log.h"
#include "aperture/pal/pal_core.h"
#include "pal_internal.h"
// clang-format on

static apBool g_pal_init = false;               // PAL initialization flag
static apMemoryAllocator *g_pal_malloc = NULL;  // PAL memory allocator

// input callback
static void (*g_pal_input_callback)(const SDL_Event *evt) = NULL;

// window resize callback
static void (*g_pal_window_resize_callback)(void) = NULL;

// window minimize callback
static void (*g_pal_window_minimize_callback)(apBool minimized) = NULL;

// ---------------------------------------------------------
void ap_pal_setInputEventsCallback(void (*callback)(const SDL_Event *evt)) {
    g_pal_input_callback = callback;
}

// ---------------------------------------------------------
void ap_pal_setWindowResizeEventCallback(void (*callback)(void)) {
    g_pal_window_resize_callback = callback;
}

// ---------------------------------------------------------
void ap_pal_setWindowMinimizeEventCallback(void (*callback)(apBool)) {
    g_pal_window_minimize_callback = callback;
}

// ---------------------------------------------------------
apError ap_pal_init(apPALInitParams *params) {
    // Sanity checks
    AP_ASSERT(params != NULL);
    AP_ASSERT(params->core_allocator != NULL);
    AP_ASSERT(params->gfx_allocator != NULL);
    AP_ASSERT(g_pal_init == false);

    AP_LOG_INFO("PAL: initializing subsystem");

    // initialize SDL subsystems
    if (!SDL_Init(SDL_INIT_EVENTS | SDL_INIT_VIDEO)) {
        AP_RETURN_ERR(AP_ERR_PAL_INIT, "PAL: failed to initialize SDL: %s",
                      SDL_GetError());
    }

    // print SDL version
    AP_LOG_DEBUG("SDL_VERSION = %d", SDL_VERSION);
    AP_LOG_DEBUG("SDL_GetVersion() => %d", SDL_GetVersion());

    g_pal_init = true;  // set PAL initialization flag
    AP_LOG_INFO("PAL: subsystem initialized");

    // set up memory allocators
    g_pal_malloc = params->core_allocator;
    ap_pal_gfxSetMemoryAllocator(params->gfx_allocator);

    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_pal_wasInit(void) { return g_pal_init; }

// ---------------------------------------------------------
void ap_pal_shutDown(void) {
    AP_LOG_INFO("PAL: shutting down subsystem");
    if (SDL_WasInit(0)) {
        SDL_Quit();  // shut down SDL subsystems
    }

    // reset global variables
    g_pal_input_callback = NULL;            // reset input callback
    g_pal_window_resize_callback = NULL;    // reset window resize callback
    g_pal_window_minimize_callback = NULL;  // reset window minimize callback
    g_pal_malloc = NULL;                    // reset PAL memory allocator
    g_pal_init = false;                     // reset PAL initialization flag
}

// ---------------------------------------------------------
void ap_pal_pollEvents(apPALEvent *event) {
    SDL_Event sdl_evt;

    // sanity checks
    AP_ASSERT(g_pal_init == true);
    AP_ASSERT(g_pal_malloc != NULL);

    // poll SDL events
    while (SDL_PollEvent(&sdl_evt)) {
        switch (sdl_evt.type) {
            case SDL_EVENT_QUIT:
                *event = AP_PAL_EVT_QUIT;
                return;
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
                // input events
                // ------------
                if (g_pal_input_callback != NULL) {
                    g_pal_input_callback(&sdl_evt);
                }
                *event = AP_PAL_EVT_INPUT;
                return;
            case SDL_EVENT_WINDOW_MAXIMIZED:
            case SDL_EVENT_WINDOW_RESIZED:
                // window resize event
                // -------------------
                if (g_pal_window_resize_callback != NULL) {
                    g_pal_window_resize_callback();
                }
                *event = AP_PAL_EVT_GFX_CTX_RESIZE;
                return;
            case SDL_EVENT_WINDOW_MINIMIZED:
                // window minimized event
                // ----------------------
                if (g_pal_window_minimize_callback != NULL) {
                    g_pal_window_minimize_callback(true);
                }
                *event = AP_PAL_EVT_GFX_CTX_MINIMIZE;
                return;

            case SDL_EVENT_WINDOW_RESTORED:
                // window maximized event
                // ----------------------
                if (g_pal_window_minimize_callback != NULL) {
                    g_pal_window_minimize_callback(false);
                }
                *event = AP_PAL_EVT_GFX_CTX_MAXIMIZE;
                return;

            default:
                break;
        }
    }

    *event = AP_PAL_EVT_NONE;
}
