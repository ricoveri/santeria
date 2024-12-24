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
 * vk_swapchain.c
 * ---------------
 * Vulkan: Core functions
 */

// clang-format off
#include "gl/vk/vk.h"
#include "gl/vk/vk_swapchain.h"
// clang-format on

// Memory allocator
static apMemoryAllocator* g_vk_swap_allocator = NULL;

// submodule initialization flag
static apBool g_vk_swap_init = false;

// ---------------------------------------------------------
void ap_vk_swap_destroySwapChainSupportDetails(
    apVkSwapChainSupportDetails* details) {
    AP_MEM_FREE(g_vk_swap_allocator, details->formats);
    AP_MEM_FREE(g_vk_swap_allocator, details->presentModes);
    AP_MEM_FREE(g_vk_swap_allocator, details);
}

// ---------------------------------------------------------
apError ap_vk_swap_querySwapChainSupport(apVkSwapChainSupportDetails** details,
                                         VkPhysicalDevice device,
                                         VkSurfaceKHR surface) {
    // get the surface capabilities
    // ----------------------------
    apError err = ap_mem_malloc(g_vk_swap_allocator, (void**)details,

                                sizeof(apVkSwapChainSupportDetails));
    if (err != AP_OK) {
        return err;
    }
    AP_MEM_ZERO(*details, sizeof(apVkSwapChainSupportDetails));
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface,
                                              &(*details)->capabilities);

    // get the surface formats
    // ----------------------------

    // 1. get the number of surface formats
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface,
                                         &(*details)->formatCount, NULL);

    // 2. get the surface formats
    if ((*details)->formatCount != 0) {
        apError err =
            ap_mem_malloc(g_vk_swap_allocator, (void**)&(*details)->formats,
                          (*details)->formatCount * sizeof(VkSurfaceFormatKHR));
        if (err != AP_OK) {
            ap_vk_swap_destroySwapChainSupportDetails(*details);
            return err;
        }
        vkGetPhysicalDeviceSurfaceFormatsKHR(
            device, surface, &(*details)->formatCount, (*details)->formats);
    }

    // get the presentation modes
    // ----------------------------

    // 1. get the number of presentation modes
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        device, surface, &(*details)->presentModeCount, NULL);

    // 2. get the presentation modes
    if ((*details)->presentModeCount != 0) {
        // details.presentModes.resize(presentModeCount);
        apError err = ap_mem_malloc(
            g_vk_swap_allocator, (void**)&(*details)->presentModes,
            (*details)->presentModeCount * sizeof(VkPresentModeKHR));
        if (err != AP_OK) {
            ap_vk_swap_destroySwapChainSupportDetails(*details);
            return err;
        }
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface,
                                                  &(*details)->presentModeCount,
                                                  (*details)->presentModes);
    }

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_swap_init(apMemoryAllocator* allocator) {
    AP_ASSERT(allocator);

    // Set up the memory allocator
    g_vk_swap_allocator = allocator;

    // Set initialized flag
    g_vk_swap_init = true;

    return AP_OK;
}

// ---------------------------------------------------------
void ap_vk_swap_shutDown(void) {
    AP_LOG_DEBUG("vk: shutting down Vulkan swapchain submodule");
    g_vk_swap_allocator = NULL;

    // Reset initialized flag
    g_vk_swap_init = false;
}
