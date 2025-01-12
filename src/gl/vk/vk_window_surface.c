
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
 * vk_window_surface.c
 * ---------------
 * Vulkan: Window surface management
 */

#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/log.h"
#include "gl/vk/vk_window_surface.h"
#include "pal/pal_vulkan.h"
// clang-format on

// Vulkan window surface
static VkSurfaceKHR g_vk_wsurf_surface = VK_NULL_HANDLE;
static snMemoryAllocator* g_vk_wsurf_allocator = NULL;
static snBool g_vk_wsurf_init = false;

// ---------------------------------------------------------
void sn_vk_wsurf_init(snMemoryAllocator* allocator) {
    SN_ASSERT(allocator);

    // Set up the memory allocator
    g_vk_wsurf_allocator = allocator;

    // Set initialized flag
    g_vk_wsurf_init = true;
}

// ---------------------------------------------------------
void sn_vk_wsurf_shutDown(VkInstance instance) {
    // Cleanup window surface
    SN_LOG_DEBUG("vk: destroying window surface ...");
    if (g_vk_wsurf_surface != VK_NULL_HANDLE && instance != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(instance, g_vk_wsurf_surface, NULL);
        g_vk_wsurf_surface = VK_NULL_HANDLE;
    }

    // Reset memory allocator
    g_vk_wsurf_allocator = NULL;

    // Reset initialized flag
    g_vk_wsurf_init = false;
}

// ---------------------------------------------------------
snError sn_vk_wsurf_createWindowSurface(snPALGraphicsContext* ctx,
                                        VkInstance instance) {
    SN_ASSERT(g_vk_wsurf_init);
    SN_ASSERT(instance != VK_NULL_HANDLE);
    SN_ASSERT(ctx);

    // Create the window surface
    SN_LOG_DEBUG("vk: creating window surface from PAL ...");

    // Create the window surface
    snError err = sn_pal_VkCreateSurface(ctx, instance, &g_vk_wsurf_surface);
    if (err != SN_OK) {
        return err;
    }

    SN_LOG_DEBUG("vk: window surface created successfully");

    return SN_OK;
}

// ---------------------------------------------------------
VkSurfaceKHR sn_vk_wsurf_getSurface(void) {
    SN_ASSERT(g_vk_wsurf_init);
    SN_ASSERT(g_vk_wsurf_surface != VK_NULL_HANDLE);

    return g_vk_wsurf_surface;
}
