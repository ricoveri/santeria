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
 * vk_swapchain.h
 * ---------------
 * Vulkan: Swap chain management
 */

#ifndef AP_VK_SWAP_H
#define AP_VK_SWAP_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/memory/memory.h"
#include "aperture/error.h"
#include "aperture/log.h"
#include "gl/vk/vk.h"
// clang-format on

/**
 * @struct apVkSwapChainSupportDetails
 * @brief Structure that holds details about swap chain support.
 *
 * This structure contains information about the swap chain support details
 * for a Vulkan surface. It includes the surface capabilities, available
 * formats, and present modes.
 *
 */
typedef struct apVkSwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;  // surface capabilities
    VkSurfaceFormatKHR* formats;            // available surface formats
    apUInt32 formatCount;            // number of available surface formats
    VkPresentModeKHR* presentModes;  // available present modes
    apUInt32 presentModeCount;       // number of available present modes
} apVkSwapChainSupportDetails;       // swap chain support details

/**
 * @brief Initializes the Vulkan swapchain submodule.
 *
 * This function sets up the Vulkan swapchain submodule using the provided
 * memory allocator.
 *
 * @param allocator A pointer to the memory allocator to be used for swapchain
 * initialization.
 * @return Returns an apError code indicating the success or failure of the
 * initialization.
 */
apError ap_vk_swap_init(apMemoryAllocator* allocator);

/**
 * @brief Shuts down the Vulkan swapchain submodule.
 *
 * This function is responsible for properly shutting down and cleaning up
 * the Vulkan swapchain submodule resources. It should be called during the
 * cleanup phase of the application to ensure that all swapchain-related
 * resources are released correctly.
 */
void ap_vk_swap_shutDown(void);

/**
 * @brief Destroys the swap chain support details by freeing allocated memory.
 *
 * This function releases the memory allocated for the formats, present modes,
 * and the details structure itself using the specified allocator.
 *
 * @param details Pointer to the apVkSwapChainSupportDetails structure to be
 * destroyed.
 */
void ap_vk_swap_destroySwapChainSupportDetails(
    apVkSwapChainSupportDetails* details);

/**
 * @brief Queries the swap chain support details for a given Vulkan physical
 * device and surface.
 *
 * @param[out] details Pointer to a pointer that will be set to the swap chain
 * support details. Must be freed using
 * ap_vk_swap_destroySwapChainSupportDetails.
 * @param[in] device The Vulkan physical device to query.
 * @param[in] surface The Vulkan surface to query.
 * @return apError Error code indicating the success or failure of the
 * operation.
 */
apError ap_vk_swap_querySwapChainSupport(apVkSwapChainSupportDetails** details,
                                         VkPhysicalDevice device,
                                         VkSurfaceKHR surface);

#endif  // !AP_VK_SWAP_H
