/*
 * Santería - A game engine in C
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
 * vk_devices.c
 * ---------------
 * Vulkan: Device configuration and management
 */

#include <vulkan/vk_enum_string_helper.h>

// clang-format off
#include "santeria/log.h"
#include "santeria/memory/memory.h"
#include "gl/vk/vk_devices.h"
#include "gl/vk/vk_swapchain.h"
// clang-format on

/**
 * @brief Structure to hold details about Vulkan queue family support.
 */
typedef struct {
    snBool hasGraphicsQueueFamily;  // does the physical device have a graphics
                                    // queue family?
    snBool hasPresentQueueFamily;   // does the physical device have a
                                    // presentation queue family?
    snUInt32 graphicsQueueFamilyIndex;  // index of the graphics queue family
    snUInt32 presentQueueFamilyIndex;  // index of the presentation queue family
} snVkQueueFamilySupportDetails;

/**
 * @brief Parameters for checking Vulkan queue family support.
 * @see ap_vk_dev_checkQueueFamilySupport
 */
typedef struct {
    VkPhysicalDevice device;                      // Vulkan physical device
    VkPhysicalDeviceProperties deviceProperties;  // device properties
    VkSurfaceKHR surface;                         // Vulkan surface
    snVkQueueFamilySupportDetails* details;  // queue family support details
} snVkCheckQueFamilySupportParams;  // check queue family support parameters

static VkDevice g_vk_dev_ldev = VK_NULL_HANDLE;  // Vulkan logical device
static VkPhysicalDevice g_vk_dev_pdev =
    VK_NULL_HANDLE;  // Vulkan physical device

static snMemoryAllocator* g_vk_dev_allocator = NULL;  // memory allocator
static snBool g_vk_dev_init = false;  // submodule initialized flag

/**
 * @brief Structure to hold information about the physical device
 */
static struct {
    snBool hasGraphicsQueueFamily;  // does the physical device have a graphics
                                    // queue family?
    snBool hasPresentationQueueFamily;  // does the physical device have a
                                        // presentation queue family?
    snUInt32 graphicsQueueFamilyIndex;  // index of the graphics queue family
    snUInt32 presentationQueueFamilyIndex;  // index of the presentation queue
                                            // family
} g_vk_dev_physicalDeviceInfo = {0};

/**
 * @brief An array of required Vulkan device extension names.
 *
 * This array contains the names of Vulkan device extensions that are
 * required for the application to function correctly. Currently, it
 * includes only the VK_KHR_SWAPCHAIN_EXTENSION_NAME, which is necessary
 * for creating and managing swapchains.
 */
const char* SN_VK_REQUIRED_DEVICE_EXTENSIONS[] = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
};
// The number of required device extensions
#define SN_VK_REQUIRED_DEVICE_EXTENSIONS_COUNT \
    (sizeof(SN_VK_REQUIRED_DEVICE_EXTENSIONS) / sizeof(const char*))

// ---------------------------------------------------------
snError sn_vk_dev_init(snMemoryAllocator* allocator) {
    SN_ASSERT(allocator);

    // Set up the memory allocator
    g_vk_dev_allocator = allocator;

    // Set initialized flag
    g_vk_dev_init = true;

    return SN_OK;
}

/**
 * @brief Checks if the given physical device supports swap chain functionality.
 *
 * This function evaluates whether the specified physical device has the
 * necessary capabilities to support swap chains, which are essential for
 * rendering operations in Vulkan.
 *
 * @param physicalDevice The Vulkan physical device to check.
 * @param surface The Vulkan surface to check against.
 * @return snBool True if the physical device supports swap chains, false
 * otherwise.
 */
static snBool sn_vk_dev_checkPhysicalDeviceSwapChainSupport(
    VkPhysicalDevice device, VkSurfaceKHR surface) {
    // query the swapchain support details
    // -----------------------------------
    snVkSwapChainSupportDetails* details = NULL;
    snError err = sn_vk_swap_querySwapChainSupport(&details, device, surface);
    if (err != SN_OK) {
        SN_LOG_ERROR("vk: failed to query swapchain support details: %s",
                     sn_err_getLastError());
        return false;
    }

    // check if the device has swapchain support
    snBool hasSwapChainSupport =
        details->formatCount != 0 && details->presentModeCount != 0;

    // free the swapchain support details
    sn_vk_swap_destroySwapChainSupportDetails(details);

    return hasSwapChainSupport;
}

/**
 * @brief Checks if a Vulkan device supports the required extensions.
 *
 * This function queries the available extensions for a given Vulkan device
 * and checks if all the required extensions are supported.
 *
 * @param device The Vulkan device to check for extension support.
 * @param requiredExtensions An array of required extension names.
 * @param requiredExtensionCount The number of required extensions.
 * @return snBool True if all required extensions are supported, false
 * otherwise.
 */
static snBool sn_vk_dev_checkPhysicalDeviceExtensionSupport(
    VkPhysicalDevice device, const char** requiredExtensions,
    snUInt32 requiredExtensionCount) {
    SN_ASSERT(device != VK_NULL_HANDLE);
    SN_ASSERT(g_vk_dev_allocator);
    SN_ASSERT(g_vk_dev_init);

    // log required extensions
    // the macro might be overkill, but I wanna make sure that
    // the required extensions are logged only in debug mode
    // (especially that for loop)
#ifdef SN_CONFIG_DEBUG
    SN_LOG_DEBUG("vk: required extensions count: %u", requiredExtensionCount);
    SN_LOG_DEBUG("vk: required extensions from physical device:");
    for (snUInt32 i = 0; i < requiredExtensionCount; i++) {
        SN_LOG_DEBUG("\t>> %s", requiredExtensions[i]);
    }
#endif

    // Get available extensions present in the physical device
    // -------------------------------------------------------
    snUInt32 availableExtensionCount;
    vkEnumerateDeviceExtensionProperties(device, NULL, &availableExtensionCount,
                                         NULL);

    //
    VkExtensionProperties* availableExtensions = NULL;
    sn_mem_malloc(g_vk_dev_allocator, (void**)&availableExtensions,
                  availableExtensionCount * sizeof(VkExtensionProperties));
    SN_MEM_ZERO(availableExtensions,
                availableExtensionCount * sizeof(VkExtensionProperties));

    vkEnumerateDeviceExtensionProperties(device, NULL, &availableExtensionCount,
                                         availableExtensions);

#ifdef SN_CONFIG_DEBUG
    SN_LOG_DEBUG("vk: available extensions count: %u", availableExtensionCount);
    SN_LOG_DEBUG("vk: available extensions from physical device:");
    for (snUInt32 i = 0; i < availableExtensionCount; i++) {
        SN_LOG_DEBUG("\t>> %s", availableExtensions[i].extensionName);
    }
#endif

    // Check if all required extensions are supported
    snUInt32 requiredExtensionMatchCount = 0;
    for (snUInt32 i = 0; i < availableExtensionCount; i++) {
        for (snUInt32 j = 0; j < requiredExtensionCount; j++) {
            if (strcmp(availableExtensions[i].extensionName,
                       requiredExtensions[j]) == 0) {
                SN_LOG_DEBUG("vk: found required extension: %s",
                             requiredExtensions[j]);
                requiredExtensionMatchCount++;
            }
        }
    }

    // free the list of available extensions
    SN_MEM_FREE(g_vk_dev_allocator, availableExtensions);

    // return true if all required extensions are supported
    return requiredExtensionMatchCount == requiredExtensionCount;
}

/**
 * @brief Checks feature support in queue families of a Vulkan physical device.
 *
 * This function checks whether queue families in a Vulkan physical device
 * support the required features for rendering operations. These features
 * include graphics and presentation capabilities. Support for these features
 * are set in the details structure (see apVkQueueFamilySupportDetails).
 *
 * @param params A pointer to a structure containing the parameters
 *               required to check queue family support.
 * @return An error code of type snError indicating the result of the check.
 */
static snError sn_vk_dev_checkQueueFamilySupport(
    snVkCheckQueFamilySupportParams* params) {
    // sanity checks
    SN_ASSERT(params->details);
    SN_ASSERT(params->device);
    SN_ASSERT(params->surface);
    SN_ASSERT(g_vk_dev_init);
    SN_ASSERT(g_vk_dev_allocator);

    // just in case, we set an clean state for the details
    SN_MEM_ZERO(params->details, sizeof(snVkQueueFamilySupportDetails));

    // First of all, we need to get the number of queue families
    // present in the physical device
    snUInt32 queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(params->device, &queueFamilyCount,
                                             NULL);

    // create a list to hold all queue families' properties
    VkQueueFamilyProperties* queueFamilies = VK_NULL_HANDLE;
    snError err =
        sn_mem_malloc(g_vk_dev_allocator, (void**)&queueFamilies,
                      queueFamilyCount * sizeof(VkQueueFamilyProperties));
    if (err != SN_OK) {
        SN_RETURN_ERR(SN_ERR_VK_NO_SUITABLE_QUEUE_FAMILIES,
                      "vk: failed to allocate memory for queue families");
    }

    // we query the queue families' properties, this time storing them
    vkGetPhysicalDeviceQueueFamilyProperties(params->device, &queueFamilyCount,
                                             queueFamilies);

    for (snUInt32 qfam_index = 0; qfam_index < queueFamilyCount; qfam_index++) {
        if (params->details->hasGraphicsQueueFamily &&
            params->details->hasPresentQueueFamily) {
            // no need to continue if we have already found the queue families
            SN_LOG_DEBUG(
                "vk: both graphics and presentation queue families found, "
                "moving on ...");
            break;
        }

        // check if the device has at least one queue family that
        // supports graphics
        if (queueFamilies[qfam_index].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            // good, at this point we have found a queue family in
            // the physical device that supports graphics
            SN_LOG_DEBUG(
                "vk: %s: physical device queue family %d supports graphics",
                params->deviceProperties.deviceName, qfam_index);

            // set the index of the physical device queue family
            // which is located in the variable qfam_index
            params->details->graphicsQueueFamilyIndex = qfam_index;

            // set the flag indicating that we have found a queue family
            // that supports graphics
            params->details->hasGraphicsQueueFamily = true;
        }

        // Requirement #2:
        // now we check if this queue family can present images to the
        // specified window surface
        // ----------------------------------------------------------------
        VkBool32 hasPresentSupport = false;
        vkGetPhysicalDeviceSurfaceSupportKHR(
            params->device, qfam_index, params->surface, &hasPresentSupport);
        if (hasPresentSupport) {
            SN_LOG_DEBUG(
                "vk: %s: physical device queue family %d supports "
                "presentation "
                "to the window "
                "surface",
                params->deviceProperties.deviceName, qfam_index);

            // set the presentation queue family index
            // which is located in the variable qfam_index
            params->details->presentQueueFamilyIndex = qfam_index;

            // set the flag indicating that we have found a queue family
            // that supports presentation
            params->details->hasPresentQueueFamily = true;
        }
    }

    // free the list of queue families
    SN_MEM_FREE(g_vk_dev_allocator, queueFamilies);

    // all good
    return SN_OK;
}

/**
 * @brief Checks if a given Vulkan physical device is suitable for use.
 *
 * This function evaluates whether a Vulkan physical device meets the
 * criteria for suitability. It retrieves and logs the device properties and
 * features, and currently considers a device suitable according to
 * a certain criteria. This criteria includes:
 * - having at least one queue family that supports graphics
 * - having at least one queue family that can present images to the window
 * surface
 *
 * @param device The Vulkan physical device to check.
 * @param surface The Vulkan window surface to check.
 * @return snBool True if the device is suitable, false otherwise.
 */
static snBool sn_vk_dev_isPhysicalDeviceSuitable(VkPhysicalDevice device,
                                                 VkSurfaceKHR surface) {
    VkPhysicalDeviceProperties deviceProperties;  // device properties

    // get device properties
    vkGetPhysicalDeviceProperties(device, &deviceProperties);

    // log device properties
    SN_LOG_INFO("vk: found physical device: %s", deviceProperties.deviceName);
    SN_LOG_DEBUG("vk: device properties:");
    SN_LOG_DEBUG("\t>> API version: %u.%u.%u",
                 VK_VERSION_MAJOR(deviceProperties.apiVersion),
                 VK_VERSION_MINOR(deviceProperties.apiVersion),
                 VK_VERSION_PATCH(deviceProperties.apiVersion));
    SN_LOG_DEBUG("\t>> driver version: %u", deviceProperties.driverVersion);
    SN_LOG_DEBUG("\t>> vendor ID: %u", deviceProperties.vendorID);
    SN_LOG_DEBUG("\t>> device ID: %u", deviceProperties.deviceID);
    SN_LOG_DEBUG("\t>> device name: %s", deviceProperties.deviceName);
    SN_LOG_DEBUG("\t>> device type: %s",
                 string_VkPhysicalDeviceType(deviceProperties.deviceType));

    //////////////////////////////////////////////////////////////////////
    // suitability selection process include the following criterion:
    // --------------------------------------------------------------
    // that the physical device:
    // * has at least one queue family that supports graphics
    // * has at least one queue family that can
    //   present images to the window surface
    // * supports the required extensions (see:
    //   AP_VK_REQUIRED_DEVICE_EXTENSIONS)
    // * has an adequate swapchain support (see:
    //   ap_vk_dev_querySwapChainSupport)
    //////////////////////////////////////////////////////////////////////

    // queue family feature support details are stored here
    snVkQueueFamilySupportDetails queueFamilySupport = {0};

    // flags indicating whether the physical device has the required
    // features for queue families.
    snBool hasGraphicsQueueFamily = false;
    snBool hasPresentQueueFamily = false;

    // First of all, we query support for queue families we need
    // to be present in the physical device
    snError err =
        sn_vk_dev_checkQueueFamilySupport(&(snVkCheckQueFamilySupportParams){
            .device = device,
            .deviceProperties = deviceProperties,
            .surface = surface,
            .details = &queueFamilySupport,
        });
    if (err != SN_OK) {
        SN_LOG_ERROR("vk: failed to check queue family support");
    } else {
        // Requirement #1:
        // now, we check if the device has at least one queue family that
        // supports graphics
        // ----------------------------------------------------------------
        hasGraphicsQueueFamily = queueFamilySupport.hasGraphicsQueueFamily;
        if (!hasGraphicsQueueFamily) {
            SN_LOG_ERROR("vk: %s: no graphics queue family support",
                         deviceProperties.deviceName);
        } else {
            SN_LOG_DEBUG("vk: %s: device has graphics queue family support",
                         deviceProperties.deviceName);
        }

        // Requirement #2:
        // now we check if this queue family can present images to the
        // specified window surface
        // ----------------------------------------------------------------
        hasPresentQueueFamily = queueFamilySupport.hasPresentQueueFamily;
        if (!hasPresentQueueFamily) {
            SN_LOG_ERROR("vk: %s: no present queue family support",
                         deviceProperties.deviceName);
        } else {
            SN_LOG_DEBUG("vk: %s: has present queue family support",
                         deviceProperties.deviceName);
        }
    }

    // Requirement #3:
    // now we check if the device supports the required extensions
    // (see: AP_VK_REQUIRED_DEVICE_EXTENSIONS)
    // we'll need to make sure that extensions such as
    // VK_KHR_SWAPCHAIN_EXTENSION_NAME are supported
    // which are essential for having a viable framebuffer
    // infrastructure (swapchain et al.) These are covered in
    // AP_VK_REQUIRED_DEVICE_EXTENSIONS
    // ----------------------------------------------------------------
    snBool hasRequiredExtensions =
        sn_vk_dev_checkPhysicalDeviceExtensionSupport(
            device, SN_VK_REQUIRED_DEVICE_EXTENSIONS,
            SN_VK_REQUIRED_DEVICE_EXTENSIONS_COUNT);
    if (!hasRequiredExtensions) {
        SN_LOG_ERROR(
            "vk: %s: physical device does not support required "
            "extensions",
            deviceProperties.deviceName);
    } else {
        SN_LOG_DEBUG("vk: %s: physical device supports required extensions",
                     deviceProperties.deviceName);
    }

    // Requirement #4:
    // now we check if the device has an adequate swapchain support
    // (see: ap_vk_dev_querySwapChainSupport)
    // ----------------------------------------------------------------
    snBool hasSwapChainSupport =
        sn_vk_dev_checkPhysicalDeviceSwapChainSupport(device, surface);
    if (!hasSwapChainSupport) {
        SN_LOG_WARN(
            "vk: %s: physical device does not have adequate swapchain "
            "support",
            deviceProperties.deviceName);
    } else {
        SN_LOG_DEBUG("vk: %s: physical device has adequate swapchain support",
                     deviceProperties.deviceName);
    }

    // check if the physical device is suitable
    snBool isDeviceSuitable = hasGraphicsQueueFamily && hasPresentQueueFamily &&
                              hasRequiredExtensions && hasSwapChainSupport;

    SN_LOG_INFO("vk: %s: physical device is %s", deviceProperties.deviceName,
                isDeviceSuitable ? "SUITABLE" : "NOT SUITABLE");
    if (isDeviceSuitable) {
        // wrap up
        // --------------------------------------------------------------

        // set the index of the physical device queue family
        g_vk_dev_physicalDeviceInfo.graphicsQueueFamilyIndex =
            queueFamilySupport.graphicsQueueFamilyIndex;

        // set the flag indicating that we have found a queue family
        // that supports graphics
        g_vk_dev_physicalDeviceInfo.hasGraphicsQueueFamily = true;

        // set the index of the physical device queue family
        g_vk_dev_physicalDeviceInfo.presentationQueueFamilyIndex =
            queueFamilySupport.presentQueueFamilyIndex;

        // set the flag indicating that we have found a queue family
        // that supports presentation
        g_vk_dev_physicalDeviceInfo.hasPresentationQueueFamily = true;

        SN_LOG_INFO("vk: %s: queue family index [graphics]: %d",
                    deviceProperties.deviceName,
                    g_vk_dev_physicalDeviceInfo.graphicsQueueFamilyIndex);
        SN_LOG_INFO("vk: %s: queue family index [presentation]: %d",
                    deviceProperties.deviceName,
                    g_vk_dev_physicalDeviceInfo.presentationQueueFamilyIndex);
    }

    return isDeviceSuitable;
}

// ---------------------------------------------------------
snError sn_vk_dev_pickPhysicalDevice(VkInstance instance,
                                     VkSurfaceKHR surface) {
    SN_ASSERT(instance != VK_NULL_HANDLE);
    SN_ASSERT(g_vk_dev_allocator);
    SN_ASSERT(g_vk_dev_init);

    // Get the number of physical devices
    snUInt32 deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, NULL);

    // If no physical devices are found, return an error
    if (!deviceCount) {
        SN_RETURN_ERR(SN_ERR_VK_NO_PHYSICAL_DEVICES,
                      "no physical devices found with Vulkan support");
    }

    SN_LOG_DEBUG("vk: found %d physical device(s)", deviceCount);

    // create a list to hold all physical devices
    // found in the Vulkan instance
    VkPhysicalDevice* devices = VK_NULL_HANDLE;
    snError err = sn_mem_malloc(g_vk_dev_allocator, (void**)&devices,
                                deviceCount * sizeof(VkPhysicalDevice));
    if (err != SN_OK) {
        return err;
    }
    SN_MEM_ZERO(devices, deviceCount * sizeof(VkPhysicalDevice));

    // Get the list of physical devices
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices);

    // Pick the first suitable physical device from the list
    for (snUInt32 i = 0; i < deviceCount; i++) {
        if (sn_vk_dev_isPhysicalDeviceSuitable(devices[i], surface)) {
            // set the physical device
            g_vk_dev_pdev = devices[i];
            break;
        }
    }

    // free the list of physical devices
    SN_MEM_FREE(g_vk_dev_allocator, devices);

    // no suitable physical device found
    if (g_vk_dev_pdev == VK_NULL_HANDLE) {
        SN_RETURN_ERR(SN_ERR_VK_NO_SUITABLE_PHYSICAL_DEVICE,
                      "no suitable physical device found");
    }

    return SN_OK;  // all good
}

// ---------------------------------------------------------
void sn_vk_dev_shutDown(void) {
    SN_LOG_DEBUG("vk: shutting down Vulkan device submodule");

    // Cleanup Vulkan logical device
    if (g_vk_dev_ldev != VK_NULL_HANDLE) {
        vkDestroyDevice(g_vk_dev_ldev, NULL);
        g_vk_dev_ldev = VK_NULL_HANDLE;
    }

    // Reset physical device
    g_vk_dev_pdev = VK_NULL_HANDLE;

    // Reset memory allocator
    g_vk_dev_allocator = NULL;

    // Resetr initialized flag
    g_vk_dev_init = false;
}

/**
 * @brief Creates Vulkan device queue creation info structures.
 *
 * This function checks if the physical device has suitable queue families
 * for graphics and presentation. If the physical device has separate queue
 * families for graphics and presentation, it creates two queue creation
 * info structures, one for each queue family. Otherwise, it creates a
 * single queue creation info structure. These structures are used to create
 * the logical device. (see: sn_vk_dev_createLogicalDevice)
 *
 * @param[out] queueCreateInfo Pointer to an array of
 * VkDeviceQueueCreateInfo structures that will be allocated and populated
 *                             by this function.
 * @param[out] queueCreateInfoCount Pointer to the number of queue creation
 * info structures created.
 * @return snError Error code indicating success or failure of the
 * operation.
 */
static snError sn_vk_dev_createQueueCreateInfo(
    VkDeviceQueueCreateInfo** queueCreateInfo, snUInt32* queueCreateInfoCount) {
    SN_ASSERT(g_vk_dev_init);
    SN_ASSERT(g_vk_dev_allocator);
    SN_ASSERT(g_vk_dev_pdev != VK_NULL_HANDLE);
    SN_ASSERT(queueCreateInfoCount);

    // check if the physical device has suitable queue families
    // to begin with (see: ap_vk_dev_isPhysicalDeviceSuitable)
    if (!g_vk_dev_physicalDeviceInfo.hasGraphicsQueueFamily ||
        !g_vk_dev_physicalDeviceInfo.hasPresentationQueueFamily) {
        SN_RETURN_ERR(SN_ERR_VK_NO_SUITABLE_QUEUE_FAMILIES,
                      "vk: no queue family indices found for physical device");
    }

    *queueCreateInfoCount = 1;  // default to one queue creation info structure

    // check if the physical device has separate graphics and presentation
    // queue families, if so, we need to create two queue creation info
    // structures, one for each queue family
    if (g_vk_dev_physicalDeviceInfo.graphicsQueueFamilyIndex !=
        g_vk_dev_physicalDeviceInfo.presentationQueueFamilyIndex) {
        SN_LOG_DEBUG(
            "vk: physical device has separate graphics and presentation "
            "queue families");
        SN_LOG_DEBUG("vk: creating two VkDeviceQueueCreateInfo structures");
        *queueCreateInfoCount = 2;
    }

    // allocate memory for the queue creation info structures
    snError err =
        sn_mem_malloc(g_vk_dev_allocator, (void**)queueCreateInfo,
                      *queueCreateInfoCount * sizeof(VkDeviceQueueCreateInfo));
    if (err != SN_OK) {
        return err;
    }
    SN_MEM_ZERO(*queueCreateInfo,
                *queueCreateInfoCount * sizeof(VkDeviceQueueCreateInfo));

    // create the queue creation info structures
    // one for each queue family (graphics and presentation)
    for (snUInt32 i = 0; i < (*queueCreateInfoCount); i++) {
        // create a queue creation info structure
        (*queueCreateInfo)[i].sType =
            VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;

        // set the queue family index
        if (i == 0) {
            (*queueCreateInfo)[i].queueFamilyIndex =
                g_vk_dev_physicalDeviceInfo.graphicsQueueFamilyIndex;
        } else {
            (*queueCreateInfo)[i].queueFamilyIndex =
                g_vk_dev_physicalDeviceInfo.presentationQueueFamilyIndex;
        }

        // According to Vulkan tutorial:
        // The currently available drivers will only allow you to create a
        // small number of queues for each queue family and you don't really
        // need more than one. That's because you can create all of the
        // command buffers on multiple threads and then submit them all at
        // once on the main thread with a single low-overhead call. NOTE: I
        // will listen to them and create only one queue for this family
        (*queueCreateInfo)[i].queueCount = 1;

        // According to Vulkan tutorial:
        // Vulkan lets you assign priorities to queues to influence the
        // scheduling of command buffer execution using floating point
        // numbers between 0.0 and 1.0. This is required even if there is
        // only a single queue:
        float* queuePriority = NULL;
        err = sn_mem_malloc(g_vk_dev_allocator, (void**)&queuePriority,
                            sizeof(float));
        if (err != SN_OK) {
            return err;
        }

        // set the queue priority (it's been set to 1.0F)
        *queuePriority = 1.0F;
        (*queueCreateInfo)[i].pQueuePriorities = queuePriority;
    }

    return SN_OK;
}

/**
 * @brief Destroys an array of VkDeviceQueueCreateInfo structures.
 *
 * This function frees the memory allocated for the queue priorities in each
 * VkDeviceQueueCreateInfo structure and then frees the memory allocated for
 * the array of VkDeviceQueueCreateInfo structures itself.
 *
 * @param queueCreateInfo Pointer to an array of VkDeviceQueueCreateInfo
 * structures.
 * @param queueCreateInfoCount The number of elements in the queueCreateInfo
 * array.
 */
static void sn_vk_dev_destroyQueueCreateInfo(
    VkDeviceQueueCreateInfo* queueCreateInfo, snUInt32 queueCreateInfoCount) {
    for (snUInt32 i = 0; i < queueCreateInfoCount; i++) {
        float* queuePriority = (float*)queueCreateInfo[i].pQueuePriorities;
        SN_MEM_FREE(g_vk_dev_allocator, queuePriority);
    }
    SN_MEM_FREE(g_vk_dev_allocator, queueCreateInfo);
}

// ---------------------------------------------------------
snError sn_vk_dev_createLogicalDevice(void) {
    SN_ASSERT(g_vk_dev_init);
    SN_ASSERT(g_vk_dev_allocator);

    // having a physical device infers that we have a graphics and
    // presentation queue families selected for it (see:
    // ap_vk_dev_isPhysicalDeviceSuitable on how this is done)
    SN_ASSERT(g_vk_dev_pdev != VK_NULL_HANDLE);

    // Specifying the queues to be created
    // (see: ap_vk_dev_createQueueCreateInfo)
    // (see: ap_vk_pickPhysicalDevice)
    // -----------------------------------
    snUInt32 queueCreateInfoCount = 0;  // number of queue creation infos
    VkDeviceQueueCreateInfo* queueCreateInfos = NULL;  // queue creation infos
    snError err = sn_vk_dev_createQueueCreateInfo(&queueCreateInfos,
                                                  &queueCreateInfoCount);
    if (err != SN_OK) {
        return err;
    }

    // Specifying used device features
    // FIXME: we'll come back to this later
    // -------------------------------
    VkPhysicalDeviceFeatures deviceFeatures;
    SN_MEM_ZERO(&deviceFeatures, sizeof(VkPhysicalDeviceFeatures));

    // setting up the VkDeviceCreateInfo structure
    // to be used to create the logical device
    VkDeviceCreateInfo createInfo;
    SN_MEM_ZERO(&createInfo, sizeof(VkDeviceCreateInfo));

    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;  // structure type
    createInfo.pQueueCreateInfos = queueCreateInfos;  // queue creation info
    createInfo.queueCreateInfoCount =
        queueCreateInfoCount;  // number of queue creation infos
    createInfo.pEnabledFeatures = &deviceFeatures;  // device features

    // Device layers are deprecated: previous implementations of Vulkan
    // distinguished between instance and device specific validation layers,
    // but only instance layers are used now. The validation layers are
    // enabled on the instance (see sn_vk_createInstance), and setting them
    // here triggers a validation warning (VUID-VkDeviceCreateInfo-
    // enabledLayerCount-12384), so these fields stay empty.
    // see:
    // https://docs.vulkan.org/spec/latest/appendices/legacy.html#legacy-devicelayers
    createInfo.enabledLayerCount = 0;
    createInfo.ppEnabledLayerNames = NULL;

    // add the required device extensions
    createInfo.enabledExtensionCount = SN_VK_REQUIRED_DEVICE_EXTENSIONS_COUNT;
    createInfo.ppEnabledExtensionNames = SN_VK_REQUIRED_DEVICE_EXTENSIONS;

    // FINALLY, we create the logical device
    if (vkCreateDevice(g_vk_dev_pdev, &createInfo, NULL, &g_vk_dev_ldev) !=
        VK_SUCCESS) {
        SN_RETURN_ERR(SN_ERR_VK_LOGICAL_DEVICE_CREATE,
                      "vk: failed to create logical device");
    }

    // free the queue creation info structures used to create the logical
    // device these were allocated in ap_vk_dev_createQueueCreateInfo (see:
    // ap_vk_dev_createQueueCreateInfo)
    sn_vk_dev_destroyQueueCreateInfo(queueCreateInfos, queueCreateInfoCount);

    // log the creation of the logical device
    SN_LOG_DEBUG("vk: logical device created successfully");

    return SN_OK;
}

// ---------------------------------------------------------
VkQueue sn_vk_dev_getGraphicsQueue(void) {
    SN_ASSERT(g_vk_dev_init);
    SN_ASSERT(g_vk_dev_ldev != VK_NULL_HANDLE);

    // get the graphics queue
    VkQueue queue;
    vkGetDeviceQueue(g_vk_dev_ldev,
                     g_vk_dev_physicalDeviceInfo.graphicsQueueFamilyIndex, 0,
                     &queue);
    return queue;
}

// ---------------------------------------------------------
VkQueue sn_vk_dev_getPresentationQueue(void) {
    SN_ASSERT(g_vk_dev_init);
    SN_ASSERT(g_vk_dev_ldev != VK_NULL_HANDLE);

    // get the graphics queue
    VkQueue queue;
    vkGetDeviceQueue(g_vk_dev_ldev,
                     g_vk_dev_physicalDeviceInfo.presentationQueueFamilyIndex,
                     0, &queue);

    return queue;
}

// ---------------------------------------------------------
VkPhysicalDevice sn_vk_dev_getPhysicalDevice(void) {
    SN_ASSERT(g_vk_dev_init);
    SN_ASSERT(g_vk_dev_pdev != VK_NULL_HANDLE);

    return g_vk_dev_pdev;
}

// ---------------------------------------------------------
VkDevice sn_vk_dev_getLogicalDevice(void) {
    SN_ASSERT(g_vk_dev_init);
    SN_ASSERT(g_vk_dev_ldev != VK_NULL_HANDLE);

    return g_vk_dev_ldev;
}

// ---------------------------------------------------------
VkDevice sn_vk_dev_peekLogicalDevice(void) { return g_vk_dev_ldev; }

// ---------------------------------------------------------
snUInt32 sn_vk_dev_getGraphicsQueueFamilyIndex(void) {
    SN_ASSERT(g_vk_dev_init);
    SN_ASSERT(g_vk_dev_pdev != VK_NULL_HANDLE);

    return g_vk_dev_physicalDeviceInfo.graphicsQueueFamilyIndex;
}

// ---------------------------------------------------------
snUInt32 sn_vk_dev_getPresentationQueueFamilyIndex(void) {
    SN_ASSERT(g_vk_dev_init);
    SN_ASSERT(g_vk_dev_pdev != VK_NULL_HANDLE);

    return g_vk_dev_physicalDeviceInfo.presentationQueueFamilyIndex;
}

// ---------------------------------------------------------
// NOLINTBEGIN(bugprone-easily-swappable-parameters)
snBool sn_vk_dev_findMemoryType(VkPhysicalDevice physicalDevice,
                                snUInt32 typeBits,
                                VkMemoryPropertyFlags properties,
                                snUInt32* typeIndex) {
    SN_ASSERT(physicalDevice != VK_NULL_HANDLE);
    SN_ASSERT(typeIndex);

    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProps);

    for (snUInt32 i = 0; i < memProps.memoryTypeCount; i++) {
        snBool allowed = (typeBits & (1U << i)) != 0;
        snBool hasProps =
            (memProps.memoryTypes[i].propertyFlags & properties) == properties;
        if (allowed && hasProps) {
            *typeIndex = i;
            return true;
        }
    }
    return false;
}
// NOLINTEND(bugprone-easily-swappable-parameters)
