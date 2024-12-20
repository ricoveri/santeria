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

// FIXME: doc me
const char* const AP_VK_VALIDATION_LAYERS[] = {"VK_LAYER_KHRONOS_validation"};
#define AP_VK_VALIDATION_LAYER_COUNT \
    (sizeof(AP_VK_VALIDATION_LAYERS) / sizeof(AP_VK_VALIDATION_LAYERS[0]))

// FIMXE: doc me
#ifdef AP_CONFIG_DEBUG
#define AP_VK_ENABLE_VALIDATION_LAYERS true
#else
#define AP_VK_ENABLE_VALIDATION_LAYERS false
#endif

// FIXME: doc me
// checks if all of the requested layers are available.
static apBool ap_vk_checkValidationLayerSupport(void) {
    AP_ASSERT(g_vk_allocator != NULL);

    // the number of available validation layers
    apUInt32 availableLayerCount;

    // get the number of available layers only
    vkEnumerateInstanceLayerProperties(&availableLayerCount, NULL);

    // allocate memory for the available layers' list
    VkLayerProperties availableLayers[availableLayerCount];

    // do the same, but now get the available layers' properties into
    // availableLayers
    vkEnumerateInstanceLayerProperties(&availableLayerCount, availableLayers);

    // Next, check if all of the layers in AP_VK_VALIDATION_LAYERS exist in
    // availableLayers
    AP_LOG_DEBUG("vk: checking validation layer support");
    AP_LOG_DEBUG("vk: available validation layers count: %d",
                 availableLayerCount);
    for (apUInt32 i = 0; i < AP_VK_VALIDATION_LAYER_COUNT; i++) {
        const char* requiredLayerName = AP_VK_VALIDATION_LAYERS[i];
        apBool requiredLayerFound = false;

        // check if the required validation layer is in the available layers
        AP_LOG_DEBUG("vk: available validation layers:");
        for (apUInt32 j = 0; j < availableLayerCount; j++) {
            AP_LOG_DEBUG("=> %s", availableLayers[j].layerName);
            if (strcmp(requiredLayerName, availableLayers[j].layerName) == 0) {
                AP_LOG_DEBUG("vk: required validation layer found: %s",
                             requiredLayerName);
                requiredLayerFound = true;
                break;
            }
        }

        // at this point we know that at
        // least one of the required validation layers was not found
        if (!requiredLayerFound) {
            return false;
        }
    }

    return true;
}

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
    AP_LOG_DEBUG("vk: enabled extensions count: %d", extCount);
    AP_LOG_DEBUG("vk: enabled extensions:");
    for (apUInt32 i = 0; i < extCount; i++) {
        AP_LOG_DEBUG("=> %s", exts[i]);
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
    // -----
    // CONTINUEHERE: add VK_EXT_DEBUG_UTILS_EXTENSION_NAME if validation layers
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

/**
 * @brief Retrieves the enabled Vulkan validation layers.
 *
 * This function checks if the validation layers are supported and, if so,
 * returns the enabled validation layers and their count.
 *
 * @param[out] layers Pointer to a variable that will receive the array of
 * enabled validation layers.
 * @param[out] layerCount Pointer to a variable that will receive the count of
 * enabled validation layers.
 *
 * @return AP_OK on success, or an error code if validation layers are not
 * available.
 */
static apError ap_vk_getEnabledValidationLayers(const char* const** layers,
                                                apUInt32* layerCount) {
    AP_ASSERT(layers != NULL);
    AP_ASSERT(layerCount != NULL);

    if (!ap_vk_checkValidationLayerSupport()) {
        AP_RETURN_ERR(AP_ERR_VK_VALIDATION_LAYERS_UNAVAILABLE,
                      "vk: validation layers requested, but not available!");
    }

    // return the enabled validation layers
    *layers = AP_VK_VALIDATION_LAYERS;
    *layerCount = AP_VK_VALIDATION_LAYER_COUNT;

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

    // get enabled validation layers
    // --------------------------
    // Initialize enabled validation layers for Vulkan if validation layers are
    // enabled.
    const char* const* enabledValidationLayers = NULL;  // validation layer list
    apUInt32 enabledValidationLayerCount = 0;  // number of validation layers
    /* FIXME: this is currently crashing vulkan when creating the instance */
    // I guess it is because validations layers need to be fully set up
    if (AP_VK_ENABLE_VALIDATION_LAYERS) {
        err = ap_vk_getEnabledValidationLayers(&enabledValidationLayers,
                                               &enabledValidationLayerCount);
        if (err != AP_OK) {
            return err;
        }
    }

    // get enabled extensions
    // --------------------------
    // specify the required global extensions. Vulkan is a platform agnostic
    // API, which means that you need an extension to interface with the window
    // system, which we will get from PAL.
    apUInt32 enabledExtensionCount = 0;
    const char* const* enabledExtensionNames = NULL;
    err = ap_vk_getEnabledExtensions(&enabledExtensionNames,
                                     &enabledExtensionCount);
    if (err != AP_OK) {
        return err;
    }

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

        // global extensions
        // --------------------------
        .enabledExtensionCount = enabledExtensionCount,
        .ppEnabledExtensionNames = enabledExtensionNames,

        // validation layers
        // --------------------------
        .enabledLayerCount = enabledValidationLayerCount,
        .ppEnabledLayerNames = enabledValidationLayers,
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

    // Reset memory allocator
    g_vk_allocator = NULL;
}
