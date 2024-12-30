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
 * vk_debug.h
 * ---------------
 * Vulkan: Debug messenger implementation
 * ---------------
 * Ownership:
 * - Debug messenger
 */

#ifndef AP_VK_DEBUG_H
#define AP_VK_DEBUG_H

#include <vulkan/vulkan.h>

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
// clang-format on

/**
 * @brief Populates a VkDebugUtilsMessengerCreateInfoEXT structure with default
 * values.
 *
 * This function initializes the provided VkDebugUtilsMessengerCreateInfoEXT
 * structure with default values for creating a Vulkan debug messenger. It sets
 * the structure type, message severity, message types, callback function, and
 * user data.
 *
 * @param createInfo A pointer to the VkDebugUtilsMessengerCreateInfoEXT
 * structure to be populated.
 */
void ap_vk_debug_populateMessengerCreateInfo(
    VkDebugUtilsMessengerCreateInfoEXT* createInfo);

/**
 * @brief Sets up the Vulkan debug messenger.
 *
 * This function initializes and configures the Vulkan debug messenger, which
 * is used to handle debug messages from the Vulkan API. It sets the severity
 * and message types to be handled by the callback function and creates the
 * debug messenger using the specified instance.
 *
 * @param instance Pointer to the Vulkan instance.
 * @param debugMessenger Pointer to the debug messenger handle to be created.
 * @return apError Returns AP_OK on success, or an appropriate error code on
 * failure.
 */
apError ap_vk_debug_createMessenger(VkInstance* instance);

/**
 * @brief Destroys the Vulkan debug messenger.
 *
 * This function cleans up and destroys the debug messenger associated with the
 * given Vulkan instance.
 *
 * @param instance The Vulkan instance whose debug messenger is to be destroyed.
 */
void ap_vk_debug_destroyMessenger(VkInstance instance);

#endif  // AP_VK_DEBUG_H
