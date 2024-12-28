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

#ifndef AP_VK_DEV_H
#define AP_VK_DEV_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/memory/memory.h"
#include "aperture/error.h"
#include "aperture/log.h"
#include "gl/vk/vk.h"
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
 * @return Returns an apError code indicating the success or failure of the
 * operation.
 */
apError ap_vk_dev_pickPhysicalDevice(VkInstance instance, VkSurfaceKHR surface);

/**
 * @brief Initializes the Vulkan device.
 *
 * This function sets up the Vulkan device using the provided memory allocator.
 *
 * @param allocator A pointer to an apMemoryAllocator structure that will be
 * used for memory allocation during the initialization process.
 *
 * @return An apError code indicating the success or failure of the
 * initialization.
 */
apError ap_vk_dev_init(apMemoryAllocator* allocator);

/**
 * @brief Shuts down the Vulkan device.
 *
 * This function is responsible for properly shutting down and cleaning up
 * the Vulkan device, releasing any resources that were allocated during
 * its operation.
 */
void ap_vk_dev_shutDown(void);

/**
 * @brief Creates a logical device for Vulkan.
 *
 * This function initializes and creates a logical device for Vulkan operations.
 *
 * @return Returns an apError code indicating the success or failure of the
 * operation.
 */
apError ap_vk_dev_createLogicalDevice(void);

/**
 * @brief Retrieves the Vulkan graphics queue.
 *
 * This function returns the Vulkan graphics queue which is used for
 * submitting graphics commands to the GPU.
 *
 * @return VkQueue The Vulkan graphics queue handle.
 */
VkQueue ap_vk_dev_getGraphicsQueue(void);

/**
 * @brief Retrieves the Vulkan presentation queue.
 *
 * This function returns the Vulkan queue that is used for presentation
 * operations. The presentation queue is responsible for presenting rendered
 * images to the display.
 *
 * @return VkQueue The Vulkan presentation queue.
 */
VkQueue ap_vk_dev_getPresentationQueue(void);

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
VkPhysicalDevice ap_vk_dev_getPhysicalDevice(void);

/**
 * @brief Retrieves the logical Vulkan device.
 *
 * @return VkDevice The logical Vulkan device.
 */
VkDevice ap_vk_dev_getLogicalDevice(void);

/**
 * @brief Retrieves the index of the graphics queue family.
 *
 * @return apUInt32 The index of the graphics queue family.
 */
apUInt32 ap_vk_dev_getGraphicsQueueFamilyIndex(void);

/**
 * @brief Retrieves the index of the presentation queue family.
 *
 * @return apUInt32 The index of the presentation queue family.
 */
apUInt32 ap_vk_dev_getPresentationQueueFamilyIndex(void);

#endif  // !AP_VK_DEV_H
