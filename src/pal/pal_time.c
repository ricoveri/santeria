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
 * pal_time.c
 * ---------------
 * PAL: time-related functions
 */

// clang-format off
#include "aperture/pal/pal_time.h"
#include "SDL3/SDL_timer.h"
#include "aperture/types.h"
#include "pal_internal.h"
// clang-format on

// ---------------------------------------------------------
apUInt64 ap_time_getTicksNS(void) {
    // FIXME: asserts for the usual stuff
    // FIXME: PAL init
    return SDL_GetTicksNS();
}

// ---------------------------------------------------------
apUInt64 ap_time_getTicks(void) {
    // FIXME: asserts for the usual stuff
    // FIXME: PAL init
    return SDL_GetTicks();
}
