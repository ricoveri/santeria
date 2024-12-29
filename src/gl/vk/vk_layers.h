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
 * vk_layers.h
 * ---------------
 * Vulkan: Layer configuration and management
 * ---------------
 * Ownership:
 * - A list of all enabled Vulkan layers
 */

#ifndef AP_VK_LAYER_H
#define AP_VK_LAYER_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/types.h"
#include "aperture/error.h"
#include "aperture/memory/memory.h"
// clang-format on

// Enable validation layers only in debug mode
#ifdef AP_CONFIG_DEBUG
#define AP_VK_ENABLE_VALIDATION_LAYERS true
#else
#define AP_VK_ENABLE_VALIDATION_LAYERS false
#endif

/**
 * @brief Initializes the Vulkan layer submodule.
 *
 * This function initializes the Vulkan layer submodule by setting up the
 * memory allocator and setting the initialization flag.
 *
 * @param allocator The memory allocator to be used by the Vulkan layer
 * submodule.
 * @return apError Error code indicating the success or failure of the
 * operation.
 */
apError ap_vk_layer_init(apMemoryAllocator* allocator);

/**
 * @brief Shuts down the Vulkan layer submodule.
 *
 * This function logs a debug message indicating that the Vulkan layer submodule
 * is being shut down and resets the memory allocator.
 */
void ap_vk_layer_shutDown(void);

/**
 * @brief Retrieves the enabled Vulkan layers.
 *
 * This function checks if the layers are supported and, if so,
 * returns the enabled layers and their count.
 *
 * @param[out] layers Pointer to a variable that will receive the array of
 * enabled layers.
 * @param[out] layerCount Pointer to a variable that will receive the count of
 * enabled layers.
 *
 * @return AP_OK on success, or an error code if layers are not
 * available.
 */
apError ap_vk_layer_getEnabledLayers(const char* const** layers,
                                     apUInt32* layerCount);

#endif  // AP_VK_LAYER_H
