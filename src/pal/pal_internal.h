/*
 * Santería - A game engine in C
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
 * pal_internal.h
 * ---------------
 * PAL: Internal functions
 */

#ifndef AP_PALINTERNAL_H
#define AP_PALINTERNAL_H

// SDL3
#include <SDL3/SDL.h>

// clang-format off
#include "aperture/prereqs.h"
// clang-format on

//////////////////////////
// Core subsystem
//////////////////////////

// snPALGraphicsContext structure implementation
typedef struct snPALGraphicsContext {
    SDL_Window *window;  // SDL window
} snPALGraphicsContext;

/**
 * @brief Sets the memory allocator for the graphics low level subsystem.
 *
 * This function allows the user to specify a custom memory allocator
 * to be used by the graphics subsystem. This can be useful for
 * integrating with custom memory management systems or for tracking
 * memory usage.
 *
 * @param allocator A pointer to the memory allocator to be used.
 */
void ap_pal_gfxSetMemoryAllocator(apMemoryAllocator *allocator);

/**
 * @brief Sets the callback function to handle input events.
 *
 * This function registers a callback that will be invoked whenever an input
 * event occurs.
 *
 * @param callback A pointer to a function that takes a constant SDL_Event
 * pointer as an argument. This function will be called with the event data
 * whenever an input event is detected.
 */
void ap_pal_setInputEventsCallback(void (*callback)(const SDL_Event *evt));

/**
 * @brief Sets the callback function to be called when the window is resized.
 *
 * This function registers a callback that will be invoked whenever the window
 * is resized. The callback function should accept two parameters: the new width
 * and height of the window.
 *
 * @param callback A pointer to the callback function that will handle window
 *                 resize events. The callback function should have the
 * following signature: void callback(snUInt32 width, snUInt32 height);
 */
void ap_pal_setWindowResizeEventCallback(void (*callback)(void));

/**
 * @brief Sets the callback function to be called when the window minimize event
 * occurs.
 *
 * @param callback A pointer to a function that takes a single parameter of type
 * snBool indicating whether the window is minimized (true) or not (false).
 */
void ap_pal_setWindowMinimizeEventCallback(void (*callback)(snBool minimized));
#endif  // AP_PALINTERNAL_H
