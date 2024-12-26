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
 *
 * @var apVkInitParams::core_allocator
 * Core memory module allocator.
 *
 * @var apVkInitParams::wsurf_allocator
 * Window surface submodule memory allocator.
 *
 * @var apVkInitParams::layer_allocator
 * Layer submodule memory allocator.
 *
 * @var apVkInitParams::ext_allocator
 * Extension submodule memory allocator.
 *
 * @var apVkInitParams::dev_allocator
 * Device submodule memory allocator.
 *
 * @var apVkInitParams::gfx_ctx
 * Graphics context.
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
    apGfxCtx* gfx_ctx;                    // graphics context from PAL
} apVkInitParams;

apError ap_vk_init(apVkInitParams* params);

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
