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
 * vk_window_surface.h
 * ---------------
 * Vulkan: Window surface management
 * ---------------
 * Ownership:
 * - A Vulkan window surface
 */

#ifndef SN_VK_WSURF_H
#define SN_VK_WSURF_H

#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
// clang-format on

/**
 * @brief Initializes the Vulkan window surface module.
 *
 * This function sets up the necessary resources and state for the Vulkan
 * window surface module using the provided memory allocator.
 *
 * @param allocator A pointer to the memory allocator to be used for
 *                  allocating resources.
 */
void sn_vk_wsurf_init(snMemoryAllocator* allocator);

/**
 * @brief Shuts down the Vulkan surface.
 *
 * This function is responsible for cleaning up and releasing any resources
 * associated with the Vulkan surface.
 *
 * @param instance The Vulkan instance to shut down.
 */
void sn_vk_wsurf_shutDown(VkInstance instance);

/**
 * @brief Creates a Vulkan window surface.
 *
 * This function creates a window surface for the given Vulkan instance.
 *
 * @param ctx The graphics context containing the window for which the surface
 * @param instance The Vulkan instance for which the window surface is to be
 * created.
 * @return Returns an snError code indicating the success or failure of the
 * operation.
 */
snError sn_vk_wsurf_createWindowSurface(snPALGraphicsContext* ctx,
                                        VkInstance instance);

/**
 * @brief Retrieves the Vulkan surface.
 *
 * This function returns the Vulkan surface (VkSurfaceKHR) used by the
 * application.
 *
 * @return VkSurfaceKHR The Vulkan surface handle.
 */
VkSurfaceKHR sn_vk_wsurf_getSurface(void);

#endif  // !SN_VK_WSURF_H
