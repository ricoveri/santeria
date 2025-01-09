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
 * pal_core.h
 * ---------------
 * PAL: Core functions
 */

#ifndef AP_PAL_CORE_H
#define AP_PAL_CORE_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
// clang-format on

/**
 * @struct apPALInitParams
 * @brief Structure to hold initialization parameters for the PAL (Platform
 * Abstraction Layer).
 *
 * This structure contains the memory allocators required for initializing the
 * PAL.
 *
 * @var apPALInitParams::core_allocator
 * Core memory allocator used for general memory allocation within the PAL.
 *
 * @var apPALInitParams::gfx_allocator
 * Graphics core memory allocator used for memory allocation related to graphics
 * operations within the PAL.
 */
typedef struct apPALInitParams {
    apMemoryAllocator *core_allocator;  // core memory allocator
    apMemoryAllocator *gfx_allocator;   // graphics core memory allocator
} apPALInitParams;

/**
 * @brief Initializes the PAL (Platform Abstraction Layer) with the given
 * parameters.
 *
 * This function sets up the necessary environment and resources for the PAL to
 * operate.
 *
 * @param params A pointer to an apInitParams structure containing
 * initialization parameters.
 * @return An apError code indicating the success or failure of the
 * initialization.
 */
apError ap_pal_init(apPALInitParams *params);

/**
 * @brief Checks if the PAL (Platform Abstraction Layer) was initialized.
 *
 * This function returns a boolean value indicating whether the PAL has been
 * successfully initialized.
 *
 * @return apBool - Returns true if the PAL was initialized, false otherwise.
 */
apBool ap_pal_wasInit(void);

/**
 * @brief Shuts down the PAL (Platform Abstraction Layer).
 *
 * This function is responsible for performing any necessary cleanup
 * and shutdown procedures for the PAL. It should be called when the
 * PAL is no longer needed, typically during the shutdown sequence of
 * the application.
 *
 * @return apError Returns an error code indicating the success or failure
 *                 of the shutdown operation.
 */
void ap_pal_shutDown(void);

/**
 * @enum apPALEvent
 * @brief Enumeration for PAL (Platform Abstraction Layer) events.
 *
 * This enumeration defines the possible events that can be handled by the PAL.
 *
 */
typedef enum {
    AP_PAL_EVT_NONE = 0,          // no event
    AP_PAL_EVT_QUIT,              // quit event
    AP_PAL_EVT_INPUT,             // input event
    AP_PAL_EVT_GFX_CTX_RESIZE,    // graphics context resize event
    AP_PAL_EVT_GFX_CTX_MINIMIZE,  // graphics context minimize event
    AP_PAL_EVT_GFX_CTX_MAXIMIZE,  // graphics context maximize event
} apPALEvent;

/**
 * @brief Polls for platform-specific events.
 *
 * This function checks for any pending platform-specific events and populates
 * the provided `apPALEvent` structure with the event details if an event is
 * found.
 *
 * @param event A pointer to an `apPALEvent` structure that will be filled with
 *              the details of the event if one is found.
 */
void ap_pal_pollEvents(apPALEvent *event);

#endif  // AP_PAL_CORE_H
