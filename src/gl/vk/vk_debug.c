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
 * vk_debug.c
 * ---------------
 * Vulkan: Debug messenger implementation
 */

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "gl/vk/vk_debug.h"
// clang-format on

// Debug messenger
static VkDebugUtilsMessengerEXT g_vk_debug_messenger = VK_NULL_HANDLE;

APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-parameter")
// NOLINTBEGIN(misc-unused-parameters, bugprone-easily-swappable-parameters)
//  ---------------------------------------------------------
/**
 * @brief Callback function for Vulkan debug messages.
 *
 * This function is called by the Vulkan validation layers whenever a debug
 * message is generated. It logs messages with severity level of warning or
 * higher.
 *
 * @param messageSeverity The severity of the message. This can be one of the
 *                        VkDebugUtilsMessageSeverityFlagBitsEXT values.
 * @param messageType The type of the message. This can be one of the
 *                    VkDebugUtilsMessageTypeFlagsEXT values.
 * @param pCallbackData A pointer to a VkDebugUtilsMessengerCallbackDataEXT
 * structure containing details about the message.
 * @param pUserData A pointer to user data specified when the callback was
 * registered.
 *
 * @return Always returns VK_FALSE to indicate that the Vulkan call should not
 * be aborted.
 */
static VKAPI_ATTR VkBool32 VKAPI_CALL
ap_vk_debug_callback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                     VkDebugUtilsMessageTypeFlagsEXT messageType,
                     const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
                     void* pUserData) {
    if (messageSeverity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT) {
        AP_LOG_DEBUG("validation layer: [%s]: %s",
                     string_VkDebugUtilsMessageTypeFlagBitsEXT(messageType),
                     pCallbackData->pMessage);
    }
    return VK_FALSE;
}
// NOLINTEND(misc-unused-parameters, bugprone-easily-swappable-parameters)
APERTURE_CLANG_SUPPRESS_WARNING_POP

/**
 * @brief Creates a debug utils messenger for the specified Vulkan instance.
 *
 * This function retrieves the address of the `vkCreateDebugUtilsMessengerEXT`
 * function from the Vulkan instance and calls it to create a debug utils
 * messenger.
 *
 * @param instance The Vulkan instance to associate the debug utils messenger
 * with.
 * @param pCreateInfo A pointer to a `VkDebugUtilsMessengerCreateInfoEXT`
 * structure containing the information about how the messenger should be
 * created.
 * @param pAllocator A pointer to a `VkAllocationCallbacks` structure that
 * controls host memory allocation, or `NULL` to use the default allocator.
 * @param pDebugMessenger A pointer to a `VkDebugUtilsMessengerEXT` handle in
 * which the created debug utils messenger will be returned.
 * @return `VK_SUCCESS` on success, or `VK_ERROR_EXTENSION_NOT_PRESENT` if the
 * function `vkCreateDebugUtilsMessengerEXT` is not found.
 */
static VkResult ap_vk_debug_createDebugUtilsMessengerEXT(
    VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT* pCreateInfo,
    const VkAllocationCallbacks* pAllocator,
    VkDebugUtilsMessengerEXT* pDebugMessenger) {
    // From the Vulkan tutorial:
    // https://vulkan-tutorial.com/Drawing_a_triangle/Setup/Validation_layers
    // ---------------------------------------------------------
    // This struct should be passed to the vkCreateDebugUtilsMessengerEXT
    // function to create the VkDebugUtilsMessengerEXT object. Unfortunately,
    // because this function is an extension function, it is not automatically
    // loaded. We have to look up its address ourselves using
    // vkGetInstanceProcAddr. get the function pointer
    PFN_vkCreateDebugUtilsMessengerEXT func =
        (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
            instance, "vkCreateDebugUtilsMessengerEXT");

    // call the function
    if (func != NULL) {
        return func(instance, pCreateInfo, pAllocator, pDebugMessenger);
    }

    return VK_ERROR_EXTENSION_NOT_PRESENT;
}

/**
 * @brief Destroys a Vulkan Debug Utils Messenger.
 *
 * This function attempts to destroy a Vulkan Debug Utils Messenger by obtaining
 * the function pointer to the `vkDestroyDebugUtilsMessengerEXT` function and
 * calling it. If the function pointer is not found, a warning is logged.
 *
 * @param instance The Vulkan instance associated with the debug messenger.
 * @param debugMessenger The debug messenger to be destroyed.
 * @param pAllocator Optional allocator used for host memory allocation.
 */
static void ap_vk_debug_destroyDebugUtilsMessengerEXT(
    VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger,
    const VkAllocationCallbacks* pAllocator) {
    AP_LOG_DEBUG("vk: destroying debug messenger");
    // get the function pointer to the destroy function
    PFN_vkDestroyDebugUtilsMessengerEXT func =
        (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
            instance, "vkDestroyDebugUtilsMessengerEXT");

    // From Vulkan tutorial:
    // https://vulkan-tutorial.com/Drawing_a_triangle/Setup/Validation_layers

    // Since the debug messenger is specific to our Vulkan instance and its
    // layers, it needs to be explicitly specified as first argument. You will
    // also see this pattern with other child objects later on. Since the debug
    // messenger is specific to our Vulkan instance and its layers, it needs to
    // be explicitly specified as first argument. You will also see this pattern
    // with other child objects later on.

    // The VkDebugUtilsMessengerEXT object also needs to be cleaned up with a
    // call to vkDestroyDebugUtilsMessengerEXT. Similarly to
    // vkCreateDebugUtilsMessengerEXT the function needs to be explicitly
    // loaded.

    // if found, call the function
    if (func != NULL) {
        func(instance, debugMessenger, pAllocator);
        AP_LOG_DEBUG("vk: debug messenger destroyed successfully");
    } else {
        AP_LOG_WARN(
            "vk: debug messenger not destroyed, "
            "vkDestroyDebugUtilsMessengerEXT "
            "function not found");
    }
}

// ---------------------------------------------------------
void ap_vk_debug_populateMessengerCreateInfo(
    VkDebugUtilsMessengerCreateInfoEXT* createInfo) {
    // zero out the structure
    AP_MEM_ZERO(createInfo, sizeof(VkDebugUtilsMessengerCreateInfoEXT));

    // set the structure type
    createInfo->sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;

    // set the severity and message types to be handled by the callback
    createInfo->messageSeverity =
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
        VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    createInfo->messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                              VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                              VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;

    // set the callback function
    createInfo->pfnUserCallback = ap_vk_debug_callback;

    // set the user data
    createInfo->pUserData = NULL;  // Optional
}

// ---------------------------------------------------------
apError ap_vk_debug_createMessenger(VkInstance* instance) {
    AP_LOG_DEBUG("vk: setting up debug messenger");

    VkDebugUtilsMessengerCreateInfoEXT createInfo = {0};

    // configure the debug messenger
    // --------------------------
    ap_vk_debug_populateMessengerCreateInfo(&createInfo);

    // create the debug messenger via its proxy function
    // --------------------------
    if (ap_vk_debug_createDebugUtilsMessengerEXT(*instance, &createInfo, NULL,
                                                 &g_vk_debug_messenger) !=
        VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_DEBUG_MESSENGER,
                      "vk: error setting up debug messenger");
    }

    AP_LOG_DEBUG("vk: debug messenger set up successfully");
    return AP_OK;
}

// ---------------------------------------------------------
void ap_vk_debug_destroyMessenger(VkInstance instance) {
    // Destroy the debug messenger
    if (g_vk_debug_messenger != VK_NULL_HANDLE && instance != VK_NULL_HANDLE) {
        ap_vk_debug_destroyDebugUtilsMessengerEXT(instance,
                                                  g_vk_debug_messenger, NULL);
        // reset the global variable
        g_vk_debug_messenger = VK_NULL_HANDLE;
    }

    AP_LOG_DEBUG("vk: debug messenger destroyed");
}
