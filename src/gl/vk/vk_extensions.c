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
 * vk_extensions.c
 * ---------------
 * Vulkan: Extension configuration and management
 */

#include <vulkan/vulkan.h>

// clang-format off
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "pal/pal_vulkan.h"
#include "gl/vk/vk_extensions.h"
#include "gl/vk/vk_layers.h"
// clang-format on

static apMemoryAllocator* g_vk_ext_allocator = NULL;  // memory allocator
static apBool g_vk_ext_init = false;  // Vulkan extension initialization flag
static char** g_vk_ext_enabledExtensions = NULL;  // enabled extensions

// ---------------------------------------------------------
apError ap_vk_ext_init(apMemoryAllocator* allocator) {
    // Initialize Vulkan extension submodule
    AP_LOG_DEBUG("vk: initializing Vulkan extension submodule");

    // Set up the memory allocator
    g_vk_ext_allocator = allocator;

    // Set initialization flag
    g_vk_ext_init = true;

    return AP_OK;
}

// ---------------------------------------------------------
void ap_vk_ext_shutDown(void) {
    // Shutdown Vulkan extension submodule
    AP_LOG_DEBUG("vk: shutting down Vulkan extension submodule");

    // Free global extension list
    AP_MEM_FREE(g_vk_ext_allocator, g_vk_ext_enabledExtensions);

    // Reset memory allocator
    g_vk_ext_allocator = NULL;

    // Reset initialization flag
    g_vk_ext_init = false;
}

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
APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-parameter")
// NOLINTBEGIN(misc-unused-parameters)
static inline void ap_vk_ext_logEnabledExtensions(
    const char* const* enabledExtensionNames, apUInt32 enableExtensionCount) {
    AP_LOG_DEBUG("vk: enabled extension(s) count: %d", enableExtensionCount);
    AP_LOG_DEBUG("vk: enabled extension(s):");
    for (apUInt32 i = 0; i < enableExtensionCount; i++) {
        AP_LOG_DEBUG("\t>> %s", enabledExtensionNames[i]);
    }
}
// NOLINTEND(misc-unused-parameters)
APERTURE_CLANG_SUPPRESS_WARNING_POP

/**
 * @brief Retrieves the list of required Vulkan extensions.
 *
 * This function populates the provided pointers with the list of required
 * Vulkan extensions and the count of those extensions.
 *
 * @param[out] exts Pointer to an array of strings that will be filled with
 *                  the names of the required extensions.
 * @param[out] extCount Pointer to an unsigned integer that will be filled
 *                      with the number of required extensions.
 *
 * @return apError Error code indicating the success or failure of the
 * operation.
 */
static apError ap_vk_ext_getRequiredExtensions(const char* const** exts,
                                               apUInt32* extCount) {
    AP_ASSERT(g_vk_ext_init);
    AP_ASSERT(g_vk_ext_allocator);

    apUInt32 palRequiredExtCount =
        0;  // number of required extensions (from PAL)
    const char* const* palRequiredExtNames =
        NULL;  // required extensions (from PAL)

    // get the strictly required Vulkan instance extensions
    // from PAL (Platform Abstraction Layer)
    apError err = ap_pal_VkGetRequiredInstanceExt(&palRequiredExtNames,
                                                  &palRequiredExtCount);
    if (err != AP_OK) {
        return err;
    }

    // NOTE: at this point, only strictly required extensions are enabled.
    // This is a good starting point, but we might need to enable more, and
    // put them in these variables.
    if (AP_VK_ENABLE_VALIDATION_LAYERS) {
        // add VK_EXT_debug_utils extension
        // --------------------------
        apUInt32 enabledExtensionCount = palRequiredExtCount + 1;

        // free previously allocated memory (if any)
        AP_MEM_FREE(g_vk_ext_allocator, g_vk_ext_enabledExtensions);

        // allocate memory for enabled extensions
        err = ap_mem_malloc(g_vk_ext_allocator,
                            (void**)&g_vk_ext_enabledExtensions,
                            enabledExtensionCount * sizeof(char*));
        if (err != AP_OK) {
            return err;
        }

        // // copy required extensions from PAL
        for (apUInt32 i = 0; i < palRequiredExtCount; i++) {
            g_vk_ext_enabledExtensions[i] = (char*)palRequiredExtNames[i];
        }

        // // add VK_EXT_debug_utils extension
        g_vk_ext_enabledExtensions[enabledExtensionCount - 1] =
            VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

        // return enabled extensions
        *exts = (const char* const*)g_vk_ext_enabledExtensions;
        *extCount = enabledExtensionCount;
    }

    else {
        // return required extensions straigth from PAL
        *exts = palRequiredExtNames;
        *extCount = palRequiredExtCount;
    }

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_ext_getEnabledExtensions(
    const char* const** enabledExtensionNames,
    apUInt32* enabledExtensionCount) {
    AP_ASSERT(g_vk_ext_init);
    AP_ASSERT(g_vk_ext_allocator);

    // NOTE: at the moment, only required extensions are enabled.
    apError err = ap_vk_ext_getRequiredExtensions(enabledExtensionNames,
                                                  enabledExtensionCount);
    if (err == AP_OK) {
        // log the enabled extensions
        ap_vk_ext_logEnabledExtensions(*enabledExtensionNames,
                                       *enabledExtensionCount);
    }

    return err;
}
