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
 * vk_core.h
 * ---------------
 * Vulkan: Core functions
 * ---------------
 * Ownership
 * - The Vulkan instance
 * - The debug messenger
 * - Draw synchronization primitives (FIXME: subject to change)
 * - Draw command buffer (FIXME: subject to change)
 * ---------------
 */

#ifndef AP_VK_CORE_H
#define AP_VK_CORE_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/memory/memory.h"
#include "aperture/error.h"
#include "aperture/log.h"
#include "aperture/pal/pal.h"
// clang-format on

/**
 * @struct apVkInitParams
 * @brief Structure containing initialization parameters for Vulkan.
 *
 * This structure holds various memory allocators and a graphics context
 * required for initializing Vulkan components.
 */
typedef struct apVkInitParams {
    apMemoryAllocator* core_allocator;  // core memory module allocator
    apMemoryAllocator*
        wsurf_allocator;  // window surface submodule memory allocator
    apMemoryAllocator* layer_allocator;  // layer submodule memory allocator
    apMemoryAllocator* ext_allocator;    // extension submodule memory allocator
    apMemoryAllocator* dev_allocator;    // device submodule memory allocator
    apMemoryAllocator* swap_allocator;   // swapchain submodule memory allocator
    apMemoryAllocator*
        pipeline_allocator;               // pipeline submodule memory allocator
    apMemoryAllocator* shader_allocator;  // shader submodule memory allocator
    apMemoryAllocator* command_allocator;  // command submodule memory allocator
    apGfxCtx* gfx_ctx;                     // graphics context from PAL
} apVkInitParams;

/**
 * @brief Initializes the Vulkan core with the given parameters.
 *
 * This function sets up the necessary Vulkan resources and configurations
 * based on the provided initialization parameters.
 *
 * @param params A pointer to an apVkInitParams structure containing the
 *               initialization parameters.
 *
 * @return An apError code indicating the success or failure of the
 * initialization.
 */
apError ap_vk_init(apVkInitParams* params);

// FIXME: move me to a dedicated submodule
// e.g. vk_draw.c/vk_draw.h
/**
 * @brief Renders a single frame using Vulkan.
 *
 * This function is responsible for rendering one frame in the Vulkan rendering
 * pipeline. It should be called once per frame to update the display with the
 * latest rendered content.
 */
void ap_vk_drawOneFrame(void);

/**
 * @brief Shuts down the Vulkan core subsystem.
 *
 * This function is responsible for cleaning up and releasing all resources
 * associated with the Vulkan core subsystem. It should be called during the
 * application's shutdown sequence to ensure proper resource management and
 * avoid memory leaks.
 */
void ap_vk_shutDown(void);

#endif /* AP_VK_CORE_H */
