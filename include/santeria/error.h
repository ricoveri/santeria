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
 * error.h
 * ---------------
 * Error handling
 */

#ifndef SN_ERROR_H
#define SN_ERROR_H

// clang-format off
#include "santeria/prereqs.h"
// clang-format on

#define SN_RETURN_ERR(err_code, ...)  \
    sn_err_setLastError(__VA_ARGS__); \
    return err_code

// error type
typedef enum {
    SN_OK = 0,
    SN_ERR_INOP,  // Inoperative (not implemented)
    // PAL errors (see: pal/pal.h)
    // ---------------------------------------------------------
    SN_ERR_PAL_INIT,                   // Error initializing PAL
    SN_ERR_PAL_GFX_CTX_NEW,            // Error creating a new graphics context
    SN_ERR_PAL_GFX_GET_VK_INST_EXT,    // Error getting Vulkan instance
                                       // extensions
    SN_ERR_PAL_GFX_CREATE_VK_SURFACE,  // Error creating a Vulkan surface
    SN_ERR_PAL_GFX_GET_CTX_SIZE,       // Error getting the context size
    SN_ERR_PAL_GFX_CTX_SHOW,           // Error showing a graphics context
    SN_ERR_PAL_GFX_CTX_PRESENT,        // Error presenting a graphics context
    SN_ERR_PAL_THREAD_INIT,            // Error initializing the thread system
    SN_ERR_PAL_THREAD_MUTEX_INIT,      // Error initializing a mutex
    SN_ERR_PAL_THREAD_COND_INIT,       // Error initializing a condition
    SN_ERR_PAL_JOB_WAIT,               // Awaited job would never run
    SN_ERR_PAL_JOB_WAIT_IN_JOB,        // A job tried to wait for jobs
    SN_ERR_IN_BIND_ACTION,             // Error registering an input action
    SN_ERR_IN_GET_ACTION_STATUS,       // Error getting the status of an input
                                       // action

    // Memory management errors (see: memory/memory.h)
    // ---------------------------------------------------------
    SN_ERR_MEM_ALLOC_NEW,  // Error creating a new memory allocator
    SN_ERR_MEM_NULL,       // Memory allocator could not allocate memory

    // Collection errors (see: collection/collection.h)
    // ---------------------------------------------------------
    SN_ERR_CL_QUEUE_NEW,      // Error creating a new queue
    SN_ERR_CL_QUEUE_DESTROY,  // Error destroying a queue
    SN_ERR_CL_QUEUE_ENQUEUE,  // Error enqueuing an item
    SN_ERR_CL_QUEUE_DEQUEUE,  // Error dequeuing an item
    SN_ERR_CL_HMAP_NEW,       // Error creating a new hash map
    SN_ERR_CL_HMAP_INSERT,    // Error inserting an item into a hash map
    SN_ERR_CL_HMAP_REMOVE,    // Error removing an item from a hash map
    SN_ERR_CL_HMAP_GET,       // Error getting an item from a hash map
    SN_ERR_CL_LIST_NEW,       // Error creating a new list
    SN_ERR_CL_LIST_INSERT,    // Error inserting an item into a list
    SN_ERR_CL_LIST_REMOVE,    // Error removing an item from a list
    SN_ERR_CL_LIST_GET,       // Error getting an item from a list

    // Configuration variable errors (see: cvar.h)
    // ---------------------------------------------------------
    SN_ERR_CVAR_INIT,            // Error initializing configuration variables
    SN_ERR_CVAR_HELP_REQUESTED,  // Help requested from command line arguments
    SN_ERR_CVAR_NOT_FOUND,       // Configuration variable not found
    SN_ERR_CVAR_SET,             // Error setting a configuration variable
    SN_ERR_CVAR_INTEGRITY,    // Error checking the integrity of a configuration
                              // variable
    SN_ERR_CVAR_PARSE_ARGS,   // Error parsing configuration arguments
    SN_ERR_CVAR_CONFIG_FILE,  // Error reading configuration file
    SN_ERR_CVAR_CONFIG_TOML_VALUE,  // Error reading TOML value

    // Frontend errors (see: frontend.h)
    // ---------------------------------------------------------
    SN_ERR_FE_INVALID_ARGV,  // Invalid command-line arguments

    // File system errors (see: file.h)
    // ---------------------------------------------------------
    SN_ERR_FILE_OPEN,  // Error opening a file
    SN_ERR_FILE_SEEK,  // Error seeking in a file
    SN_ERR_FILE_READ,  // Error reading a file

    // Renderer errors (see: gl/gl.h)
    // ---------------------------------------------------------
    SN_ERR_VK_INSTANCE_CREATE,  // Failed to create a Vulkan instance
    SN_ERR_VK_VALIDATION_LAYERS_UNAVAILABLE,  // Validation layers requested but
                                              // not available
    SN_ERR_VK_DEBUG_MESSENGER,                // Failed to set up debug
                                              // messenger
    SN_ERR_VK_NO_PHYSICAL_DEVICES,            // No physical devices found
    SN_ERR_VK_NO_SUITABLE_PHYSICAL_DEVICE,    // No suitable physical device
    SN_ERR_VK_LOGICAL_DEVICE_CREATE,          // Failed to create a logical
                                              // device
    SN_ERR_VK_NO_SUITABLE_QUEUE_FAMILIES,     // No suitable queue families
    SN_ERR_VK_SWAPCHAIN_CREATE,               // Failed to create a swap chain
    SN_ERR_VK_SWAPCHAIN_CREATE_FRAMEBUFFERS,  // Failed to create framebuffers
    SN_ERR_VK_IMAGE_VIEW_CREATE,              // Failed to create image views
    SN_ERR_VK_SHADER_MODULE_CREATE,        // Failed to create a shader module
    SN_ERR_VK_SHADER_COMPILE,              // Failed to compile a shader
    SN_ERR_VK_PIPELINE_LAYOUT_CREATE,      // Failed to create a pipeline layout
    SN_ERR_VK_PIPELINE_RENDERPASS_CREATE,  // Failed to create a render pass
    SN_ERR_VK_PIPELINE_CREATE,           // Failed to create a graphics pipeline
    SN_ERR_VK_COMMAND_POOL_CREATE,       // Failed to create a command pool
    SN_ERR_VK_COMMAND_BUFFER_CREATE,     // Failed to create a command buffer
    SN_ERR_VK_COMMAND_BUFFER_REC_BEGIN,  // Failed to begin recording a command
                                         // buffer
    SN_ERR_VK_COMMAND_BUFFER_REC_END,    // Failed to end recording a command
                                         // buffer
    SN_ERR_VK_SYNC_PRIMITIVES_CREATE,    // Failed to create a synchronization
                                         // primitive
    SN_ERR_VK_DRAW_FRAME,                // Failed to draw a frame
    SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED,  // Swap chain was recreated
    SN_ERR_VK_DRAW_WINDOW_MINIMIZED,     // Window is minimized, frame skipped
    SN_ERR_VK_BUFFER_CREATE,             // Failed to create a buffer
    SN_ERR_VK_MEMORY_ALLOC,              // Failed to allocate or bind device
                                         // memory (or no suitable type)
    SN_ERR_VK_BUFFER_UPLOAD,             // Failed to upload data to a buffer
    SN_ERR_VK_DEPTH_CREATE,              // Failed to pick a depth format or
                                         // create the depth image or view
    SN_ERR_VK_DESCRIPTOR_CREATE,         // Failed to create a descriptor set
                                         // layout, pool or set (or the UBO)
    SN_ERR_GL_NOT_INITIALIZED,           // The renderer is not initialized
    SN_ERR_GL_MESH_INVALID,              // Invalid mesh vertex or index data
    SN_ERR_GL_FRAME_NOT_STARTED,         // Draw or frame end outside a frame
    SN_ERR_GL_FRAME_ALREADY_STARTED,     // Frame begin while a frame is open
    SN_ERR_GL_INVALID_ARGUMENT,          // Invalid argument to a GL function
} snError;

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
const char* sn_err_getLastError(void);

/**
 * @brief Set the last error message.
 *
 * This function sets the last error message to the given format string and
 * arguments. The error message is stored in a static buffer and will be
 * overwritten by subsequent calls to this function.
 *
 * @param fmt The format string for the error message.
 */
void sn_err_setLastError(const char* fmt, ...)
    __attribute__((format(printf, 1, 2)));

/* Attribute Declaration: The __attribute__((format(printf, 1, 2))) attribute is
added to the declaration of sn_err_setLastError. This tells the compiler that
the first argument (fmt) is a format string and the second argument is the start
of the variable arguments, similar to printf. Security: This helps catch format
string issues at compile time, reducing the risk of format string
vulnerabilities.*/

#endif /* SN_ERROR_H */
