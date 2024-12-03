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

/*  pal.h
 *  Platform Abstraction Layer
 */

#ifndef AP_PAL_H
#define AP_PAL_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/memory/memory.h"
#include "aperture/types.h"
// clang-format on

/////////////////////
// Core functionality
/////////////////////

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

/////////////////////
// Graphics functionality
/////////////////////

/**
 * @typedef apGfxCtx
 * @brief A structure representing the graphics context in the Aperture library.
 */
typedef struct apGfxCtx apGfxCtx;

/**
 * @struct apGfxCtxOpts
 * @brief Structure to hold graphics context options.
 *
 * This structure contains options for configuring a graphics context,
 * including the width, height, and title of the context.
 *
 * @var apGfxCtxOpts::width
 * Width of the graphics context.
 *
 * @var apGfxCtxOpts::height
 * Height of the graphics context.
 *
 * @var apGfxCtxOpts::title
 * Title of the graphics context window.
 */
typedef struct {
    apUInt16 width;     // context width
    apUInt16 height;    // context height
    const char *title;  // context title (window title)
} apGfxCtxOpts;

/**
 * @brief Creates a new graphics context.
 *
 * This function initializes a new graphics context with the specified options.
 *
 * @param[out] ctx A pointer to a pointer that will receive the newly created
 * graphics context.
 * @param[in] opts A pointer to a structure containing the options for the
 * graphics context.
 *
 * @return An apError indicating the success or failure of the operation.
 */
apError ap_pal_gfxCtxNew(apGfxCtx **ctx, apGfxCtxOpts *opts);

/**
 * @brief Destroys the given graphics context.
 *
 * This function releases all resources associated with the specified
 * graphics context.
 *
 * @param ctx A pointer to the graphics context to be destroyed.
 *
 * @return An apError indicating the success or failure of the operation.
 */
apError ap_pal_gfxCtxDestroy(apGfxCtx *ctx);

/**
 * @brief Clears the graphics context with the specified color.
 *
 * This function clears the given graphics context (`ctx`) using the specified
 * color (`color`).
 *
 * @param ctx A pointer to the graphics context to be cleared.
 * @param color A pointer to the color to be used for clearing the graphics
 * context.
 * @return An `apError` indicating the success or failure of the operation.
 */
apError ap_gfx_gfxCtxClear(apGfxCtx *ctx, apColor *color);

/**
 * @brief Displays the given graphics context.
 *
 * This function shows the specified graphics context, making it visible
 * for rendering operations.
 *
 * @param ctx A pointer to the graphics context to be displayed.
 *
 * @return An apError indicating the success or failure of the operation.
 */
apError ap_pal_gfxCtxShow(apGfxCtx *ctx);

#endif  // AP_PAL_H
