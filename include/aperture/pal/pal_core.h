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
#include "aperture/memory/memory.h"
#include "aperture/types.h"
// clang-format on

/**
 * @brief Initializes the platform abstraction layer (PAL).
 *
 * This function sets up the necessary components for the PAL to operate.
 *
 * @param mem_allocator A pointer to the memory allocator to be used by the PAL.
 *
 * @return Returns an error code of type apError indicating the success or
 * failure of the initialization.
 */
apError ap_pal_init(apMemoryAllocator *mem_allocator);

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
apError ap_pal_shutDown(void);

/**
 * @enum apPALEvent
 * @brief Enumeration for PAL (Platform Abstraction Layer) events.
 *
 * This enumeration defines the possible events that can be handled by the PAL.
 *
 * @var AP_PAL_EVT_NONE
 * No event.
 *
 * @var AP_PAL_EVT_QUIT
 * Event to quit or terminate the operation.
 */
typedef enum {
    AP_PAL_EVT_NONE = 0,  // no event
    AP_PAL_EVT_QUIT,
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
 * @return `apError` indicating the success or failure of the operation.
 */
apError ap_pal_pollEvents(apPALEvent *event);

#endif  // AP_PAL_CORE_H
