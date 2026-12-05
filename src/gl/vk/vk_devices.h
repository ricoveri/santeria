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
 * vk_devices.h
 * ---------------
 * Vulkan: Device configuration and management
 * ---------------
 * Ownership:
 * - The physical device
 * - The logical device
 * - The graphics queue
 * - The presentation queue
 */

#ifndef SN_VK_DEV_H
#define SN_VK_DEV_H

#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
// clang-format on

/**
 * @brief Picks a suitable physical device for Vulkan operations.
 *
 * This function selects a physical device (GPU) from the available devices
 * in the given Vulkan instance. The selected device will be used for
 * subsequent Vulkan operations.
 *
 * @param instance The Vulkan instance containing the physical devices.
 * @param surface The Vulkan surface to be used for rendering.
 * @return Returns an snError code indicating the success or failure of the
 * operation.
 */
snError sn_vk_dev_pickPhysicalDevice(VkInstance instance, VkSurfaceKHR surface);

/**
 * @brief Initializes the Vulkan device.
 *
 * This function sets up the Vulkan device using the provided memory allocator.
 *
 * @param allocator A pointer to an snMemoryAllocator structure that will be
 * used for memory allocation during the initialization process.
 *
 * @return An snError code indicating the success or failure of the
 * initialization.
 */
snError sn_vk_dev_init(snMemoryAllocator* allocator);

/**
 * @brief Shuts down the Vulkan device.
 *
 * This function is responsible for properly shutting down and cleaning up
 * the Vulkan device, releasing any resources that were allocated during
 * its operation.
 */
void sn_vk_dev_shutDown(void);

/**
 * @brief Creates a logical device for Vulkan.
 *
 * This function initializes and creates a logical device for Vulkan operations.
 *
 * @return Returns an snError code indicating the success or failure of the
 * operation.
 */
snError sn_vk_dev_createLogicalDevice(void);

/**
 * @brief Retrieves the Vulkan graphics queue.
 *
 * This function returns the Vulkan graphics queue which is used for
 * submitting graphics commands to the GPU.
 *
 * @return VkQueue The Vulkan graphics queue handle.
 */
VkQueue sn_vk_dev_getGraphicsQueue(void);

/**
 * @brief Retrieves the Vulkan presentation queue.
 *
 * This function returns the Vulkan queue that is used for presentation
 * operations. The presentation queue is responsible for presenting rendered
 * images to the display.
 *
 * @return VkQueue The Vulkan presentation queue.
 */
VkQueue sn_vk_dev_getPresentationQueue(void);

/**
 * @brief Retrieves the physical device used by the Vulkan application.
 *
 * This function returns the VkPhysicalDevice handle that represents the
 * physical device (GPU) being used by the Vulkan application. The physical
 * device is selected during the initialization of the Vulkan instance and is
 * used for creating logical devices, querying device properties, and other
 * operations that require interaction with the physical hardware.
 *
 * @return VkPhysicalDevice The handle to the physical device.
 */
VkPhysicalDevice sn_vk_dev_getPhysicalDevice(void);

/**
 * @brief Retrieves the logical Vulkan device.
 *
 * @return VkDevice The logical Vulkan device.
 */
VkDevice sn_vk_dev_getLogicalDevice(void);

/**
 * @brief Retrieves the logical Vulkan device without asserting it exists.
 *
 * Meant for teardown paths, where initialization may have failed before the
 * logical device was created.
 *
 * @return VkDevice The logical Vulkan device, or VK_NULL_HANDLE if none.
 */
VkDevice sn_vk_dev_peekLogicalDevice(void);

/**
 * @brief Retrieves the index of the graphics queue family.
 *
 * @return snUInt32 The index of the graphics queue family.
 */
snUInt32 sn_vk_dev_getGraphicsQueueFamilyIndex(void);

/**
 * @brief Retrieves the index of the presentation queue family.
 *
 * @return snUInt32 The index of the presentation queue family.
 */
snUInt32 sn_vk_dev_getPresentationQueueFamilyIndex(void);

/**
 * @brief Finds a device memory type.
 *
 * Returns the index of the first memory type allowed by @p typeBits (as
 * reported in VkMemoryRequirements::memoryTypeBits) that has every flag in
 * @p properties.
 *
 * @param physicalDevice The physical device to query.
 * @param typeBits Bit mask of the allowed memory type indices.
 * @param properties The required memory property flags.
 * @param typeIndex Receives the memory type index on success.
 * @return true when a matching type exists, false otherwise.
 */
snBool sn_vk_dev_findMemoryType(VkPhysicalDevice physicalDevice,
                                snUInt32 typeBits,
                                VkMemoryPropertyFlags properties,
                                snUInt32* typeIndex);

#endif  // !SN_VK_DEV_H
