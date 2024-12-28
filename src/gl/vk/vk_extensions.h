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
 * vk_extensions.h
 * ---------------
 * Vulkan: Extension configuration and management
 * ---------------
 * Ownership:
 * - A list of all enabled Vulkan extensions
 */

#ifndef AP_VK_EXT_H
#define AP_VK_EXT_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/types.h"
#include "aperture/error.h"
#include "aperture/memory/memory.h"
// clang-format on

/**
 * @brief Initializes the Vulkan extension submodule.
 *
 * This function initializes the Vulkan extension submodule by setting up the
 * memory allocator and setting the initialization flag.
 *
 * @param allocator The memory allocator to be used by the Vulkan extension
 * submodule.
 * @return apError Error code indicating the success or failure of the
 * operation.
 */
apError ap_vk_ext_init(apMemoryAllocator* allocator);

/**
 * @brief Shuts down the Vulkan extension submodule.
 *
 * This function logs a debug message indicating that the Vulkan extension
 * submodule is being shut down and resets the memory allocator.
 */
void ap_vk_ext_shutDown(void);

/**
 * @brief Retrieves the required Vulkan instance extensions.
 *
 * This function fetches the required Vulkan instance extensions and returns
 * them through the provided pointers. Only strictly required
 * extensions are retrieved from this function.
 *
 * @note: do not try to free the memory pointed to by the returned pointers.
 * This is managed internally.
 *
 * @param[out] enabledExtensionNames Pointer to an array of required extension
 * names.
 * @param[out] enabledExtensionCount Pointer to the number of required
 * extensions.
 * @return apError Error code indicating the success or failure of the
 * operation.
 */
apError ap_vk_ext_getEnabledExtensions(
    const char* const** enabledExtensionNames, apUInt32* enabledExtensionCount);

#endif  // AP_VK_EXT_H
