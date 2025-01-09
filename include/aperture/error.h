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
 * error.h
 * ---------------
 * Error handling
 */

#ifndef AP_ERROR_H
#define AP_ERROR_H

// clang-format off
#include "aperture/prereqs.h"
// clang-format on

#define AP_RETURN_ERR(err_code, ...)  \
    ap_err_setLastError(__VA_ARGS__); \
    return err_code

// error type
typedef enum {
    AP_OK = 0,
    AP_ERR_INOP,  // Inoperative (not implemented)
    // PAL errors (see: pal/pal.h)
    // ---------------------------------------------------------
    AP_ERR_PAL_INIT,                   // Error initializing PAL
    AP_ERR_PAL_GFX_CTX_NEW,            // Error creating a new graphics context
    AP_ERR_PAL_GFX_CTX_DESTROY,        // Error destroying a graphics context
    AP_ERR_PAL_GFX_CTX_SHOW,           // Error showing a graphics context
    AP_ERR_PAL_GFX_GET_VK_INST_EXT,    // Error getting Vulkan instance
                                       // extensions
    AP_ERR_PAL_GFX_CREATE_VK_SURFACE,  // Error creating a Vulkan surface
    AP_ERR_PAL_GFX_GET_CTX_SIZE,       // Error getting the context size
    AP_ERR_PAL_SHUTDOWN,               // Error shutting down PAL
    AP_ERR_PAL_POLL_EVENTS,            // Error polling events
    AP_ERR_PAL_JOB_INIT,               // Error initializing the job system
    AP_ERR_PAL_JOB_SCHEDULE,           // Error scheduling a job
    AP_ERR_PAL_THREAD_INIT,            // Error initializing the thread system
    AP_ERR_PAL_THREAD_MUTEX_INIT,      // Error initializing a mutex
    AP_ERR_IN_BIND_ACTION,             // Error registering an input action
    AP_ERR_IN_GET_ACTION_STATUS,       // Error getting the status of an input
                                       // action

    // Memory management errors (see: memory/memory.h)
    // ---------------------------------------------------------
    AP_ERR_MEM_ALLOC_NEW,  // Error creating a new memory allocator
    AP_ERR_MEM_NULL,       // Memory allocator could not allocate memory

    // Collection errors (see: collection/collection.h)
    // ---------------------------------------------------------
    AP_ERR_CL_QUEUE_NEW,      // Error creating a new queue
    AP_ERR_CL_QUEUE_DESTROY,  // Error destroying a queue
    AP_ERR_CL_QUEUE_ENQUEUE,  // Error enqueuing an item
    AP_ERR_CL_QUEUE_DEQUEUE,  // Error dequeuing an item
    AP_ERR_CL_HMAP_NEW,       // Error creating a new hash map
    AP_ERR_CL_HMAP_INSERT,    // Error inserting an item into a hash map
    AP_ERR_CL_HMAP_REMOVE,    // Error removing an item from a hash map
    AP_ERR_CL_HMAP_GET,       // Error getting an item from a hash map
    AP_ERR_CL_LIST_NEW,       // Error creating a new list
    AP_ERR_CL_LIST_INSERT,    // Error inserting an item into a list
    AP_ERR_CL_LIST_REMOVE,    // Error removing an item from a list
    AP_ERR_CL_LIST_GET,       // Error getting an item from a list

    // Configuration variable errors (see: cvar.h)
    // ---------------------------------------------------------
    AP_ERR_CVAR_INIT,            // Error initializing configuration variables
    AP_ERR_CVAR_HELP_REQUESTED,  // Help requested from command line arguments
    AP_ERR_CVAR_NOT_FOUND,       // Configuration variable not found
    AP_ERR_CVAR_SET,             // Error setting a configuration variable
    AP_ERR_CVAR_INTEGRITY,    // Error checking the integrity of a configuration
                              // variable
    AP_ERR_CVAR_PARSE_ARGS,   // Error parsing configuration arguments
    AP_ERR_CVAR_CONFIG_FILE,  // Error reading configuration file
    AP_ERR_CVAR_CONFIG_TOML_VALUE,  // Error reading TOML value

    // Frontend errors (see: frontend.h)
    // ---------------------------------------------------------
    AP_ERR_FE_INVALID_ARGV,  // Invalid command-line arguments

    // File system errors (see: file.h)
    // ---------------------------------------------------------
    AP_ERR_FILE_OPEN,  // Error opening a file
    AP_ERR_FILE_SEEK,  // Error seeking in a file
    AP_ERR_FILE_READ,  // Error reading a file

    // Renderer errors (see: gl/gl.h)
    // ---------------------------------------------------------
    AP_ERR_VK_INSTANCE_CREATE,  // Failed to create a Vulkan instance
    AP_ERR_VK_VALIDATION_LAYERS_UNAVAILABLE,  // Validation layers requested but
                                              // not available
    AP_ERR_VK_DEBUG_MESSENGER,                // Failed to set up debug
                                              // messenger
    AP_ERR_VK_NO_PHYSICAL_DEVICES,            // No physical devices found
    AP_ERR_VK_NO_SUITABLE_PHYSICAL_DEVICE,    // No suitable physical device
    AP_ERR_VK_LOGICAL_DEVICE_CREATE,          // Failed to create a logical
                                              // device
    AP_ERR_VK_NO_SUITABLE_QUEUE_FAMILIES,     // No suitable queue families
    AP_ERR_VK_SWAPCHAIN_CREATE,               // Failed to create a swap chain
    AP_ERR_VK_SWAPCHAIN_CREATE_FRAMEBUFFERS,  // Failed to create framebuffers
    AP_ERR_VK_IMAGE_VIEW_CREATE,              // Failed to create image views
    AP_ERR_VK_SHADER_MODULE_CREATE,        // Failed to create a shader module
    AP_ERR_VK_SHADER_COMPILE,              // Failed to compile a shader
    AP_ERR_VK_PIPELINE_LAYOUT_CREATE,      // Failed to create a pipeline layout
    AP_ERR_VK_PIPELINE_RENDERPASS_CREATE,  // Failed to create a render pass
    AP_ERR_VK_PIPELINE_CREATE,           // Failed to create a graphics pipeline
    AP_ERR_VK_COMMAND_POOL_CREATE,       // Failed to create a command pool
    AP_ERR_VK_COMMAND_BUFFER_CREATE,     // Failed to create a command buffer
    AP_ERR_VK_COMMAND_BUFFER_REC_BEGIN,  // Failed to begin recording a command
                                         // buffer
    AP_ERR_VK_COMMAND_BUFFER_REC_END,    // Failed to end recording a command
                                         // buffer
    AP_ERR_VK_SYNC_PRIMITIVES_CREATE,    // Failed to create a synchronization
                                         // primitive
    AP_ERR_VK_DRAW_FRAME,                // Failed to draw a frame
    AP_ERR_VK_DRAW_SWAPCHAIN_RECREATED,  // Swap chain was recreated
} apError;

/**
 * @brief Retrieves the last error message.
 *
 * This function returns a pointer to a string containing the last error message
 * that was recorded. The returned string is managed internally and should not
 * be freed or modified by the caller.
 *
 * @return A pointer to a constant character string containing the last error
 * message.
 */
const char *ap_err_getLastError(void);

/**
 * @brief Set the last error message.
 *
 * This function sets the last error message to the given format string and
 * arguments. The error message is stored in a static buffer and will be
 * overwritten by subsequent calls to this function.
 *
 * @param fmt The format string for the error message.
 */
void ap_err_setLastError(const char *fmt, ...)
    __attribute__((format(printf, 1, 2)));

/* Attribute Declaration: The __attribute__((format(printf, 1, 2))) attribute is
added to the declaration of ap_err_setLastError. This tells the compiler that
the first argument (fmt) is a format string and the second argument is the start
of the variable arguments, similar to printf. Security: This helps catch format
string issues at compile time, reducing the risk of format string
vulnerabilities.*/

#endif /* AP_ERROR_H */
