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
 * vk_pipeline.c
 * ---------------
 * Vulkan: Graphics pipeline implementation
 */

// clang-format off
#include "gl/vk/vk.h"
#include "gl/vk/vk_pipeline.h"
// clang-format on

static apMemoryAllocator* g_vk_pipeline_allocator = NULL;  // memory allocator

// ---------------------------------------------------------
apError ap_vk_pipeline_init(apMemoryAllocator* allocator) {
    // Initialize Vulkan pipeline submodule
    AP_LOG_DEBUG("vk: initializing Vulkan pipeline submodule");

    // Set up the memory allocator
    g_vk_pipeline_allocator = allocator;

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_pipeline_createGraphicsPipeline(void) { return AP_OK; }

// ---------------------------------------------------------
void ap_vk_pipeline_shutDown(void) {
    // Shutdown Vulkan pipeline submodule
    AP_LOG_DEBUG("vk: shutting down Vulkan pipeline submodule");

    // Reset memory allocator
    g_vk_pipeline_allocator = NULL;
}
