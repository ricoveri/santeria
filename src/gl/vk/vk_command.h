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
 * vk_command.h
 * ---------------
 * Vulkan: Command buffer management
 * ---------------
 * Ownership:
 * - A Vulkan command pool
 */

#ifndef AP_VK_COMMAND_H
#define AP_VK_COMMAND_H

// clang-format off
#include "gl/vk/vk.h"
#include "aperture/prereqs.h"
#include "aperture/types.h"
#include "aperture/error.h"
#include "aperture/memory/memory.h"
// clang-format on

/**
 * @brief Initializes the Vulkan command buffer submodule.
 *
 * This function initializes the Vulkan command buffer submodule by setting up
 * the memory allocator and setting the initialization flag.
 *
 * @param allocator The memory allocator to be used by the Vulkan command buffer
 * submodule.
 * @return apError Error code indicating the success or failure of the
 * operation.
 */
apError ap_vk_command_init(apMemoryAllocator* allocator);

/**
 * @brief Shuts down the Vulkan command buffer submodule.
 *
 * @param device The Vulkan device to shut down the command buffer submodule
 *
 * for. This function shuts down the Vulkan command buffer submodule by
 * resetting the memory allocator and the initialization flag.
 */
void ap_vk_command_shutDown(VkDevice device);

/**
 * @brief Creates a Vulkan command pool.
 *
 * This function creates a Vulkan command pool for the specified device and
 * graphics queue family index.
 *
 * @param device The Vulkan device to create the command pool for.
 * @param queueFamilyIndex The index of the graphics queue family.
 * @return An error code of type apError indicating the success or failure of
 * the command pool creation.
 */
apError ap_vk_command_createCommandPool(VkDevice device,
                                        apUInt32 queueFamilyIndex);

/**
 * @brief Retrieves the Vulkan command pool.
 *
 * This function returns a handle to the Vulkan command pool that is used
 * for allocating command buffers.
 *
 * @return VkCommandPool The Vulkan command pool handle.
 */
VkCommandPool ap_vk_command_getCommandPool(void);

#endif  // !AP_VK_COMMAND_H
