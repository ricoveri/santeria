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
 * vk_ext.h
 * ---------------
 * Vulkan: Extension configuration and management
 */

#ifndef AP_VK_EXT_H
#define AP_VK_EXT_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/types.h"
#include "aperture/error.h"
// clang-format on

/**
 * @brief Retrieves the enabled Vulkan instance extensions.
 *
 * This function fetches the required Vulkan instance extensions and returns
 * them through the provided pointers. Currently, only the strictly required
 * extensions are enabled.
 *
 * @param[out] exts Pointer to an array of enabled extension names.
 * @param[out] extCount Pointer to the number of enabled extensions.
 * @return apError Error code indicating the success or failure of the
 * operation.
 */
apError ap_vk_getEnabledExtensions(const char* const** exts,
                                   apUInt32* extCount);

#endif  // AP_VK_EXT_H
