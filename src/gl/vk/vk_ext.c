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
 * vk_ext.c
 * ---------------
 * Vulkan: Extension configuration and management
 */

// clang-format off
#include "gl/vk/vk.h"
#include "gl/vk/vk_ext.h"
// clang-format on

/**
 * @brief Logs the enabled Vulkan extensions.
 *
 * This function iterates through the list of enabled Vulkan extensions and logs
 * each one.
 *
 * @param enableExtensions A pointer to an array of strings, where each string
 * is the name of an enabled extension.
 * @param enableExtensionCount The number of enabled extensions in
 * the array.
 */
static void ap_vk_logEnabledExtensions(const char* const* enableExtensions,
                                       apUInt32 enableExtensionCount) {
    AP_LOG_DEBUG("vk: enabled extension(s) count: %d", enableExtensionCount);
    AP_LOG_DEBUG("vk: enabled extension(s):");
    for (apUInt32 i = 0; i < enableExtensionCount; i++) {
        AP_LOG_DEBUG("=> %s", enableExtensions[i]);
    }
}

// ---------------------------------------------------------
apError ap_vk_getEnabledExtensions(const char* const** exts,
                                   apUInt32* extCount) {
    AP_ASSERT(exts != NULL);
    AP_ASSERT(extCount != NULL);

    apUInt32 requiredExtCount = 0;
    const char* const* requiredExtNames = NULL;

    // get the Vulkan instance extensions
    apError err = ap_pal_gfxGetRequiredVkInstanceExt(&requiredExtNames,
                                                     &requiredExtCount);
    if (err != AP_OK) {
        return err;
    }

    // FIXME: at this point, only strictly required extensions are enabled.
    // This is a good starting point, but we might need to enable more, and
    // put them in these variables.
    // -----
    // CONTINUEHERE: add VK_EXT_DEBUG_UTILS_EXTENSION_NAME if layers
    // are enabled
    // see: "Message callback" in Vulkan Tutorial
    // (https://vulkan-tutorial.com/Drawing_a_triangle/Setup/Validation_layers)
    // -----
    apUInt32 enabledExtensionCount = requiredExtCount;
    const char* const* enabledExtensionNames = requiredExtNames;

    // return the enabled extensions
    *exts = enabledExtensionNames;
    *extCount = enabledExtensionCount;

    // log the enabled extensions
    ap_vk_logEnabledExtensions(enabledExtensionNames, enabledExtensionCount);

    return AP_OK;
}
