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
 * vk_core.c
 * ---------------
 * Vulkan: Core functions
 */

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

// clang-format off
#include "gl/vk/vk_core.h"
#include "aperture/error.h"
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "aperture/types.h"
// clang-format on

// The instance is the connection between your application and
// the Vulkan library and creating it involves specifying some details about
// the engine to the driver.
static VkInstance g_vk_instance = VK_NULL_HANDLE;

// FIXME: doc me
static apMemoryAllocator* g_vk_allocator = NULL;

/**
 * @brief Logs the enabled Vulkan extensions.
 *
 * This function iterates through the list of enabled Vulkan extensions and logs
 * each one.
 *
 * @param exts A pointer to an array of strings, where each string is the name
 * of an enabled extension.
 * @param extCount The number of enabled extensions in the array.
 */
static void ap_vk_logEnabledExtensions(const char* const* exts,
                                       apUInt32 extCount) {
    for (apUInt32 i = 0; i < extCount; i++) {
        AP_LOG_DEBUG("vk: enabled extension: %s", exts[i]);
    }
}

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
static apError ap_vk_getEnabledExtensions(const char* const** exts,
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
    apUInt32 enabledExtensionCount = requiredExtCount;
    const char* const* enabledExtensionNames = requiredExtNames;

    // return the enabled extensions
    *exts = enabledExtensionNames;
    *extCount = enabledExtensionCount;

    return AP_OK;
}

/**
 * @brief Creates a Vulkan instance.
 *
 * This function initializes the Vulkan instance by setting up the necessary
 * application and engine details, enabling required extensions, and creating
 * the Vulkan instance. It logs the process and handles any errors that occur
 * during instance creation.
 *
 * @param instance Pointer to a VkInstance where the created instance will be
 * stored.
 * @return apError Returns AP_OK on success, or an appropriate error code on
 * failure.
 *
 * @details The function performs the following steps:
 * - Initializes the VkApplicationInfo structure with hardcoded application and
 * engine details.
 * - Retrieves the enabled extensions required for the Vulkan instance.
 * - Logs the enabled extensions.
 * - Initializes the VkInstanceCreateInfo structure with the application info
 * and enabled extensions.
 * - Creates the Vulkan instance using vkCreateInstance.
 * - Logs the success or failure of the instance creation.
 *
 * @note The application name, application version, engine name, and engine
 * version are currently hardcoded and need to be retrieved from the engine.
 * These are marked with FIXME comments.
 * @note Validation layers are currently not enabled. Consider enabling
 * validation layers for debugging purposes.
 *
 * @see VkApplicationInfo
 * @see VkInstanceCreateInfo
 * @see vkCreateInstance
 */
static apError ap_vk_createInstance(VkInstance* instance) {
    apError err = AP_OK;

    AP_LOG_DEBUG("vk: creating Vulkan instance");

    /**
     * @brief Initializes the VkApplicationInfo structure with application and
     * engine details.
     *
     * @details This structure is used to provide information about the
     * application and engine to the Vulkan API. The fields include the
     * application name, application version, engine name, engine version, and
     * the Vulkan API version being used.
     *
     * @note The application name, application version, engine name, and engine
     * version are currently hardcoded and need to be retrieved from the engine.
     * These are marked with FIXME comments.
     *
     * @see VkApplicationInfo
     */
    VkApplicationInfo appInfo = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pNext = NULL,
        .pApplicationName = "Aperture",  // FIXME: get the name from the engine
        .applicationVersion =
            VK_MAKE_VERSION(1, 0, 0),  // FIXME: get the version from the engine
        .pEngineName = "Aperture",     // FIXME: get the name from the engine
        .engineVersion =
            VK_MAKE_VERSION(1, 0, 0),  // FIXME: get the version from the engine
        .apiVersion = VK_API_VERSION_1_3};  // at the time of writing, 1.3 is
                                            // the latest version of Vulkan

    // get the enabled extensions
    // --------------------------
    // specify the required global extensions. Vulkan is a platform agnostic
    // API, which means that you need an extension to interface with the window
    // system, which we will get from PAL.
    apUInt32 enabledExtensionCount = 0;
    const char* const* enabledExtensionNames = NULL;
    err = ap_vk_getEnabledExtensions(&enabledExtensionNames,
                                     &enabledExtensionCount);

    // log the enabled extensions
    ap_vk_logEnabledExtensions(enabledExtensionNames, enabledExtensionCount);

    /**
     * @brief Structure specifying parameters of a newly created Vulkan
     * instance.
     *
     * This structure is used to create a Vulkan instance with the specified
     * parameters. It includes information about the application, enabled
     * extensions, and enabled layers.
     *
     * @param sType The type of this structure. Must be
     * VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO.
     * @param pNext Pointer to the next structure in a structure chain. Must be
     * NULL.
     * @param flags Reserved for future use. Must be 0.
     * @param pApplicationInfo Pointer to an instance of VkApplicationInfo
     * containing information about the application.
     * @param enabledExtensionCount The number of global extensions to enable.
     * @param ppEnabledExtensionNames Pointer to an array of enabled extension
     * names.
     * @param enabledLayerCount The number of global layers to enable.
     * @param ppEnabledLayerNames Pointer to an array of enabled layer names.
     *
     * @note Validation layers are currently not enabled. Consider enabling
     * validation layers for debugging purposes. SDL might have some involvement
     * in this process. Standard validation layers should also be considered.
     */
    VkInstanceCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pNext = NULL,
        .flags = 0,

        // specify the application information from the appInfo structure
        .pApplicationInfo = &appInfo,

        // establish the number of global extensions and their names
        .enabledExtensionCount = enabledExtensionCount,
        .ppEnabledExtensionNames = enabledExtensionNames,

        // FIXME: the vulkan tutorial does not enable validation layers
        // at the beginning. I will enable them when indicated.
        // FIXME: enable validation layers
        // FIXME: maybe SDL has to do something with this?
        // FIXME: what about standard validation layers?
        // how do they enter the picture?
        .enabledLayerCount = 0,
        .ppEnabledLayerNames = NULL,
    };

    // Create the Vulkan instance
    VkResult res = vkCreateInstance(&createInfo, NULL, instance);
    if (res != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_FAILED_TO_CREATE_INSTANCE,
                      "vk: error creating Vulkan instance: %s",
                      string_VkResult(res));
    }

    AP_LOG_DEBUG("vk: Vulkan instance created successfully");
    return err;
}

/**
 * @brief Destroys a Vulkan instance.
 *
 * This function logs a debug message indicating that a Vulkan instance is being
 * destroyed, and then calls `vkDestroyInstance` to destroy the specified Vulkan
 * instance.
 *
 * @param instance The Vulkan instance to be destroyed.
 */
static void ap_vk_destroyInstance(VkInstance instance) {
    AP_LOG_DEBUG("vk: destroying Vulkan instance");
    vkDestroyInstance(instance, NULL);
    g_vk_instance = VK_NULL_HANDLE;
}

// ---------------------------------------------------------
apError ap_vk_init(apMemoryAllocator* allocator) {
    apError err = AP_OK;

    // Initialize Vulkan
    AP_LOG_INFO("vk: initializing Vulkan");

    // Set up the memory allocator
    g_vk_allocator = allocator;

    // Create the Vulkan instance
    err = ap_vk_createInstance(&g_vk_instance);
    if (err != AP_OK) {
        return err;
    }

    AP_LOG_INFO("vk: Vulkan initialized successfully");
    return err;
}

// ---------------------------------------------------------
void ap_vk_shutDown(void) {
    // Shutdown Vulkan
    AP_LOG_INFO("vk: shutting down Vulkan");

    // Destroy the Vulkan instance
    ap_vk_destroyInstance(g_vk_instance);
}
