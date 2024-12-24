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
 * vk_devices.c
 * ---------------
 * Vulkan: Device configuration and management
 */

// clang-format off
#include "gl/vk/vk.h"
#include "gl/vk/vk_devices.h"
// clang-format on

/**
 * @struct apVkSwapChainSupportDetails
 * @brief Structure that holds details about swap chain support.
 *
 * This structure contains information about the swap chain support details
 * for a Vulkan surface. It includes the surface capabilities, available
 * formats, and present modes.
 *
 */
typedef struct apVkSwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;  // surface capabilities
    VkSurfaceFormatKHR* formats;            // available surface formats
    apUInt32 formatCount;            // number of available surface formats
    VkPresentModeKHR* presentModes;  // available present modes
    apUInt32 presentModeCount;       // number of available present modes
} apVkSwapChainSupportDetails;       // swap chain support details

/**
 * @brief Structure to hold details about Vulkan queue family support.
 */
typedef struct apVkQueueFamilySupportDetails {
    apBool hasGraphicsQueueFamily;  // does the physical device have a graphics
                                    // queue family?
    apBool hasPresentQueueFamily;   // does the physical device have a
                                    // presentation queue family?
    apUInt32 graphicsQueueFamilyIndex;  // index of the graphics queue family
    apUInt32 presentQueueFamilyIndex;  // index of the presentation queue family
} apVkQueueFamilySupportDetails;

/**
 * @brief Parameters for checking Vulkan queue family support.
 * @see ap_vk_dev_checkQueueFamilySupport
 */
typedef struct apVkCheckQueFamilySupportParams {
    VkPhysicalDevice device;                      // Vulkan physical device
    VkPhysicalDeviceProperties deviceProperties;  // device properties
    VkSurfaceKHR surface;                         // Vulkan surface
    apVkQueueFamilySupportDetails* details;  // queue family support details
} apVkCheckQueFamilySupportParams;  // check queue family support parameters

static VkDevice g_vk_dev_ldev = VK_NULL_HANDLE;  // Vulkan logical device
static VkPhysicalDevice g_vk_dev_pdev =
    VK_NULL_HANDLE;  // Vulkan physical device

static apMemoryAllocator* g_vk_dev_allocator = NULL;  // memory allocator
static apBool g_vk_dev_init = false;  // submodule initialized flag

/**
 * @brief Structure to hold information about the physical device
 */
static struct {
    apBool hasGraphicsQueueFamily;  // does the physical device have a graphics
                                    // queue family?
    apBool hasPresentationQueueFamily;  // does the physical device have a
                                        // presentation queue family?
    apUInt32 graphicsQueueFamilyIndex;  // index of the graphics queue family
    apUInt32 presentationQueueFamilyIndex;  // index of the presentation queue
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
const char* AP_VK_REQUIRED_DEVICE_EXTENSIONS[] = {
    VK_KHR_SWAPCHAIN_EXTENSION_NAME,
};
// The number of required device extensions
#define AP_VK_REQUIRED_DEVICE_EXTENSIONS_COUNT \
    (sizeof(AP_VK_REQUIRED_DEVICE_EXTENSIONS) / sizeof(const char*))

// ---------------------------------------------------------
apError ap_vk_dev_init(apMemoryAllocator* allocator) {
    AP_ASSERT(allocator);

    // Set up the memory allocator
    g_vk_dev_allocator = allocator;

    // Set initialized flag
    g_vk_dev_init = true;

    return AP_OK;
}

/**
 * @brief Destroys the swap chain support details by freeing allocated memory.
 *
 * This function releases the memory allocated for the formats, present modes,
 * and the details structure itself using the specified allocator.
 *
 * @param details Pointer to the apVkSwapChainSupportDetails structure to be
 * destroyed.
 */
static inline void ap_vk_dev_destroySwapChainSupportDetails(
    apVkSwapChainSupportDetails* details) {
    AP_MEM_FREE(g_vk_dev_allocator, details->formats);
    AP_MEM_FREE(g_vk_dev_allocator, details->presentModes);
    AP_MEM_FREE(g_vk_dev_allocator, details);
}

/**
 * @brief Queries the swap chain support details for a given Vulkan physical
 * device and surface.
 *
 * @param[out] details Pointer to a pointer that will be set to the swap chain
 * support details.
 * @param[in] device The Vulkan physical device to query.
 * @param[in] surface The Vulkan surface to query.
 * @return apError Error code indicating the success or failure of the
 * operation.
 */
static apError ap_vk_dev_querySwapChainSupport(
    apVkSwapChainSupportDetails** details, VkPhysicalDevice device,
    VkSurfaceKHR surface) {
    // get the surface capabilities
    // ----------------------------
    apError err = ap_mem_malloc(g_vk_dev_allocator, (void**)details,

                                sizeof(apVkSwapChainSupportDetails));
    if (err != AP_OK) {
        return err;
    }
    AP_MEM_ZERO(*details, sizeof(apVkSwapChainSupportDetails));
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface,
                                              &(*details)->capabilities);

    // get the surface formats
    // ----------------------------

    // 1. get the number of surface formats
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface,
                                         &(*details)->formatCount, NULL);

    // 2. get the surface formats
    if ((*details)->formatCount != 0) {
        apError err =
            ap_mem_malloc(g_vk_dev_allocator, (void**)&(*details)->formats,
                          (*details)->formatCount * sizeof(VkSurfaceFormatKHR));
        if (err != AP_OK) {
            ap_vk_dev_destroySwapChainSupportDetails(*details);
            return err;
        }
        vkGetPhysicalDeviceSurfaceFormatsKHR(
            device, surface, &(*details)->formatCount, (*details)->formats);
    }

    // get the presentation modes
    // ----------------------------

    // 1. get the number of presentation modes
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        device, surface, &(*details)->presentModeCount, NULL);

    // 2. get the presentation modes
    if ((*details)->presentModeCount != 0) {
        // details.presentModes.resize(presentModeCount);
        apError err = ap_mem_malloc(
            g_vk_dev_allocator, (void**)&(*details)->presentModes,
            (*details)->presentModeCount * sizeof(VkPresentModeKHR));
        if (err != AP_OK) {
            ap_vk_dev_destroySwapChainSupportDetails(*details);
            return err;
        }
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface,
                                                  &(*details)->presentModeCount,
                                                  (*details)->presentModes);
    }

    return AP_OK;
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
 * @return apBool True if the physical device supports swap chains, false
 * otherwise.
 */
static apBool ap_vk_dev_checkPhysicalDeviceSwapChainSupport(
    VkPhysicalDevice device, VkSurfaceKHR surface) {
    // query the swapchain support details
    // -----------------------------------
    // FIXME: something tells me that this data is gonna be used later
    // to create the actual swapchain. At the moment, we're just checking
    // if the device supports the swapchain and getting rid of the data
    // apVkSwapChainSupportDetails details;
    apVkSwapChainSupportDetails* details = NULL;
    apError err = ap_vk_dev_querySwapChainSupport(&details, device, surface);
    if (err != AP_OK) {
        AP_LOG_ERROR("vk: failed to query swapchain support details: %s",
                     ap_err_getLastError());
        return false;
    }

    // check if the device has swapchain support
    apBool hasSwapChainSupport =
        details->formatCount != 0 && details->presentModeCount != 0;

    // free the swapchain support details
    ap_vk_dev_destroySwapChainSupportDetails(details);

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
 * @return apBool True if all required extensions are supported, false
 * otherwise.
 */
static apBool ap_vk_dev_checkPhysicalDeviceExtensionSupport(
    VkPhysicalDevice device, const char** requiredExtensions,
    apUInt32 requiredExtensionCount) {
    // log required extensions
    // the macro might be overkill, but I wanna make sure that
    // the required extensions are logged only in debug mode
    // (especially that for loop)
#ifdef AP_CONFIG_DEBUG
    AP_LOG_DEBUG("vk: required extensions count: %u", requiredExtensionCount);
    AP_LOG_DEBUG("vk: required extensions from physical device:");
    for (apUInt32 i = 0; i < requiredExtensionCount; i++) {
        AP_LOG_DEBUG("\t>> %s", requiredExtensions[i]);
    }
#endif

    // Get available extensions present in the physical device
    // -------------------------------------------------------
    apUInt32 availableExtensionCount;
    vkEnumerateDeviceExtensionProperties(device, NULL, &availableExtensionCount,
                                         NULL);

    //
    VkExtensionProperties* availableExtensions = NULL;
    ap_mem_malloc(g_vk_dev_allocator, (void**)&availableExtensions,
                  availableExtensionCount * sizeof(VkExtensionProperties));
    AP_MEM_ZERO(availableExtensions,
                availableExtensionCount * sizeof(VkExtensionProperties));

    vkEnumerateDeviceExtensionProperties(device, NULL, &availableExtensionCount,
                                         availableExtensions);

#ifdef AP_CONFIG_DEBUG
    AP_LOG_DEBUG("vk: available extensions count: %u", availableExtensionCount);
    AP_LOG_DEBUG("vk: available extensions from physical device:");
    for (apUInt32 i = 0; i < availableExtensionCount; i++) {
        AP_LOG_DEBUG("\t>> %s", availableExtensions[i].extensionName);
    }
#endif

    // Check if all required extensions are supported
    apUInt32 requiredExtensionMatchCount = 0;
    for (apUInt32 i = 0; i < availableExtensionCount; i++) {
        for (apUInt32 j = 0; j < requiredExtensionCount; j++) {
            if (strcmp(availableExtensions[i].extensionName,
                       requiredExtensions[j]) == 0) {
                AP_LOG_DEBUG("vk: found required extension: %s",
                             requiredExtensions[j]);
                requiredExtensionMatchCount++;
            }
        }
    }

    // free the list of available extensions
    AP_MEM_FREE(g_vk_dev_allocator, availableExtensions);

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
 * @return An error code of type apError indicating the result of the check.
 */
static apError ap_vk_dev_checkQueueFamilySupport(
    apVkCheckQueFamilySupportParams* params) {
    // sanity checks
    AP_ASSERT(params->details);
    AP_ASSERT(params->device);
    AP_ASSERT(params->surface);

    // just in case, we set an clean state for the details
    AP_MEM_ZERO(params->details, sizeof(apVkQueueFamilySupportDetails));

    // First of all, we need to get the number of queue families
    // present in the physical device
    apUInt32 queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(params->device, &queueFamilyCount,
                                             NULL);

    // create a list to hold all queue families' properties
    VkQueueFamilyProperties* queueFamilies = VK_NULL_HANDLE;
    apError err =
        ap_mem_malloc(g_vk_dev_allocator, (void**)&queueFamilies,
                      queueFamilyCount * sizeof(VkQueueFamilyProperties));
    if (err != AP_OK) {
        AP_RETURN_ERR(AP_ERR_VK_NO_SUITABLE_QUEUE_FAMILIES,
                      "vk: failed to allocate memory for queue families");
    }

    // we query the queue families' properties, this time storing them
    vkGetPhysicalDeviceQueueFamilyProperties(params->device, &queueFamilyCount,
                                             queueFamilies);

    for (apUInt32 qfam_index = 0; qfam_index < queueFamilyCount; qfam_index++) {
        if (params->details->hasGraphicsQueueFamily &&
            params->details->hasPresentQueueFamily) {
            // no need to continue if we have already found the queue families
            AP_LOG_DEBUG(
                "vk: both graphics and presentation queue families found, "
                "moving on ...");
            break;
        }

        // check if the device has at least one queue family that
        // supports graphics
        if (queueFamilies[qfam_index].queueFlags & VK_QUEUE_GRAPHICS_BIT) {
            // good, at this point we have found a queue family in
            // the physical device that supports graphics
            AP_LOG_DEBUG(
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
            AP_LOG_DEBUG(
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
    AP_MEM_FREE(g_vk_dev_allocator, queueFamilies);

    // all good
    return AP_OK;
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
 * @return apBool True if the device is suitable, false otherwise.
 */
static apBool ap_vk_dev_isPhysicalDeviceSuitable(VkPhysicalDevice device,
                                                 VkSurfaceKHR surface) {
    VkPhysicalDeviceProperties deviceProperties;  // device properties

    // get device properties
    vkGetPhysicalDeviceProperties(device, &deviceProperties);

    // log device properties
    AP_LOG_INFO("vk: found physical device: %s", deviceProperties.deviceName);
    AP_LOG_DEBUG("vk: device properties:");
    AP_LOG_DEBUG("\t>> API version: %u.%u.%u",
                 VK_VERSION_MAJOR(deviceProperties.apiVersion),
                 VK_VERSION_MINOR(deviceProperties.apiVersion),
                 VK_VERSION_PATCH(deviceProperties.apiVersion));
    AP_LOG_DEBUG("\t>> driver version: %u", deviceProperties.driverVersion);
    AP_LOG_DEBUG("\t>> vendor ID: %u", deviceProperties.vendorID);
    AP_LOG_DEBUG("\t>> device ID: %u", deviceProperties.deviceID);
    AP_LOG_DEBUG("\t>> device name: %s", deviceProperties.deviceName);
    AP_LOG_DEBUG("\t>> device type: %s",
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
    apVkQueueFamilySupportDetails queueFamilySupport = {0};

    // flags indicating whether the physical device has the required
    // features for queue families.
    apBool hasGraphicsQueueFamily = false;
    apBool hasPresentQueueFamily = false;

    // First of all, we query support for queue families we need
    // to be present in the physical device
    apError err =
        ap_vk_dev_checkQueueFamilySupport(&(apVkCheckQueFamilySupportParams){
            .device = device,
            .deviceProperties = deviceProperties,
            .surface = surface,
            .details = &queueFamilySupport,
        });
    if (err != AP_OK) {
        AP_LOG_ERROR("vk: failed to check queue family support");
    } else {
        // Requirement #1:
        // now, we check if the device has at least one queue family that
        // supports graphics
        // ----------------------------------------------------------------
        hasGraphicsQueueFamily = queueFamilySupport.hasGraphicsQueueFamily;
        if (!hasGraphicsQueueFamily) {
            AP_LOG_ERROR("vk: %s: no graphics queue family support",
                         deviceProperties.deviceName);
        } else {
            AP_LOG_DEBUG("vk: %s: device has graphics queue family support",
                         deviceProperties.deviceName);
        }

        // Requirement #2:
        // now we check if this queue family can present images to the
        // specified window surface
        // ----------------------------------------------------------------
        hasPresentQueueFamily = queueFamilySupport.hasPresentQueueFamily;
        if (!hasPresentQueueFamily) {
            AP_LOG_ERROR("vk: %s: no present queue family support",
                         deviceProperties.deviceName);
        } else {
            AP_LOG_DEBUG("vk: %s: has present queue family support",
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
    apBool hasRequiredExtensions =
        ap_vk_dev_checkPhysicalDeviceExtensionSupport(
            device, AP_VK_REQUIRED_DEVICE_EXTENSIONS,
            AP_VK_REQUIRED_DEVICE_EXTENSIONS_COUNT);
    if (!hasRequiredExtensions) {
        AP_LOG_ERROR(
            "vk: %s: physical device does not support required "
            "extensions",
            deviceProperties.deviceName);
    } else {
        AP_LOG_DEBUG("vk: %s: physical device supports required extensions",
                     deviceProperties.deviceName);
    }

    // Requirement #4:
    // now we check if the device has an adequate swapchain support
    // (see: ap_vk_dev_querySwapChainSupport)
    // ----------------------------------------------------------------
    apBool hasSwapChainSupport =
        ap_vk_dev_checkPhysicalDeviceSwapChainSupport(device, surface);
    if (!hasSwapChainSupport) {
        AP_LOG_WARN(
            "vk: %s: physical device does not have adequate swapchain "
            "support",
            deviceProperties.deviceName);
    } else {
        AP_LOG_DEBUG("vk: %s: physical device has adequate swapchain support",
                     deviceProperties.deviceName);
    }

    // check if the physical device is suitable
    apBool isDeviceSuitable = hasGraphicsQueueFamily && hasPresentQueueFamily &&
                              hasRequiredExtensions && hasSwapChainSupport;

    AP_LOG_INFO("vk: %s: physical device is %s", deviceProperties.deviceName,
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

        AP_LOG_INFO("vk: %s: queue family index [graphics]: %d",
                    deviceProperties.deviceName,
                    g_vk_dev_physicalDeviceInfo.graphicsQueueFamilyIndex);
        AP_LOG_INFO("vk: %s: queue family index [presentation]: %d",
                    deviceProperties.deviceName,
                    g_vk_dev_physicalDeviceInfo.presentationQueueFamilyIndex);
    }

    return isDeviceSuitable;
}

// ---------------------------------------------------------
apError ap_vk_dev_pickPhysicalDevice(VkInstance instance,
                                     VkSurfaceKHR surface) {
    AP_ASSERT(instance != VK_NULL_HANDLE);
    AP_ASSERT(g_vk_dev_allocator);
    AP_ASSERT(g_vk_dev_init);

    // Get the number of physical devices
    apUInt32 deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, NULL);

    // If no physical devices are found, return an error
    if (!deviceCount) {
        AP_RETURN_ERR(AP_ERR_VK_NO_PHYSICAL_DEVICES,
                      "no physical devices found with Vulkan support");
    }

    AP_LOG_DEBUG("vk: found %d physical device(s)", deviceCount);

    // create a list to hold all physical devices
    // found in the Vulkan instance
    VkPhysicalDevice* devices = VK_NULL_HANDLE;
    apError err = ap_mem_malloc(g_vk_dev_allocator, (void**)&devices,
                                deviceCount * sizeof(VkPhysicalDevice));
    if (err != AP_OK) {
        return err;
    }
    AP_MEM_ZERO(devices, deviceCount * sizeof(VkPhysicalDevice));

    // Get the list of physical devices
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices);

    // Pick the first suitable physical device from the list
    for (apUInt32 i = 0; i < deviceCount; i++) {
        if (ap_vk_dev_isPhysicalDeviceSuitable(devices[i], surface)) {
            // set the physical device
            g_vk_dev_pdev = devices[i];
            break;
        }
    }

    // free the list of physical devices
    AP_MEM_FREE(g_vk_dev_allocator, devices);

    // no suitable physical device found
    if (g_vk_dev_pdev == VK_NULL_HANDLE) {
        AP_RETURN_ERR(AP_ERR_VK_NO_SUITABLE_PHYSICAL_DEVICE,
                      "no suitable physical device found");
    }

    return AP_OK;  // all good
}

// ---------------------------------------------------------
void ap_vk_dev_shutDown(void) {
    AP_LOG_DEBUG("vk: shutting down Vulkan device submodule");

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
 * the logical device. (see: ap_vk_dev_createLogicalDevice)
 *
 * @param[out] queueCreateInfo Pointer to an array of
 * VkDeviceQueueCreateInfo structures that will be allocated and populated
 *                             by this function.
 * @param[out] queueCreateInfoCount Pointer to the number of queue creation
 * info structures created.
 * @return apError Error code indicating success or failure of the
 * operation.
 */
static apError ap_vk_dev_createQueueCreateInfo(
    VkDeviceQueueCreateInfo** queueCreateInfo, apUInt32* queueCreateInfoCount) {
    // check if the physical device has suitable queue families
    // to begin with (see: ap_vk_dev_isPhysicalDeviceSuitable)
    if (!g_vk_dev_physicalDeviceInfo.hasGraphicsQueueFamily ||
        !g_vk_dev_physicalDeviceInfo.hasPresentationQueueFamily) {
        AP_RETURN_ERR(AP_ERR_VK_NO_SUITABLE_QUEUE_FAMILIES,
                      "vk: no queue family indices found for physical device");
    }

    *queueCreateInfoCount = 1;  // default to one queue creation info structure

    // check if the physical device has separate graphics and presentation
    // queue families, if so, we need to create two queue creation info
    // structures, one for each queue family
    if (g_vk_dev_physicalDeviceInfo.graphicsQueueFamilyIndex !=
        g_vk_dev_physicalDeviceInfo.presentationQueueFamilyIndex) {
        AP_LOG_DEBUG(
            "vk: physical device has separate graphics and presentation "
            "queue families");
        AP_LOG_DEBUG("vk: creating two VkDeviceQueueCreateInfo structures");
        *queueCreateInfoCount = 2;
    }

    // allocate memory for the queue creation info structures
    apError err =
        ap_mem_malloc(g_vk_dev_allocator, (void**)queueCreateInfo,
                      *queueCreateInfoCount * sizeof(VkDeviceQueueCreateInfo));
    if (err != AP_OK) {
        return err;
    }
    AP_MEM_ZERO(*queueCreateInfo,
                *queueCreateInfoCount * sizeof(VkDeviceQueueCreateInfo));

    // create the queue creation info structures
    // one for each queue family (graphics and presentation)
    for (apUInt32 i = 0; i < (*queueCreateInfoCount); i++) {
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
        err = ap_mem_malloc(g_vk_dev_allocator, (void**)&queuePriority,
                            sizeof(float));
        if (err != AP_OK) {
            return err;
        }

        // set the queue priority (it's been set to 1.0F)
        *queuePriority = 1.0F;
        (*queueCreateInfo)[i].pQueuePriorities = queuePriority;
    }

    return AP_OK;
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
static void ap_vk_dev_destroyQueueCreateInfo(
    VkDeviceQueueCreateInfo* queueCreateInfo, apUInt32 queueCreateInfoCount) {
    for (apUInt32 i = 0; i < queueCreateInfoCount; i++) {
        float* queuePriority = (float*)queueCreateInfo[i].pQueuePriorities;
        AP_MEM_FREE(g_vk_dev_allocator, queuePriority);
    }
    AP_MEM_FREE(g_vk_dev_allocator, queueCreateInfo);
}

// ---------------------------------------------------------
apError ap_vk_dev_createLogicalDevice(void) {
    AP_ASSERT(g_vk_dev_init);
    AP_ASSERT(g_vk_dev_allocator);

    // having a physical device infers that we have a graphics and
    // presentation queue families selected for it (see:
    // ap_vk_dev_isPhysicalDeviceSuitable on how this is done)
    AP_ASSERT(g_vk_dev_pdev != VK_NULL_HANDLE);

    // Specifying the queues to be created
    // (see: ap_vk_dev_createQueueCreateInfo)
    // (see: ap_vk_pickPhysicalDevice)
    // -----------------------------------
    apUInt32 queueCreateInfoCount = 0;  // number of queue creation infos
    VkDeviceQueueCreateInfo* queueCreateInfos = NULL;  // queue creation infos
    apError err = ap_vk_dev_createQueueCreateInfo(&queueCreateInfos,
                                                  &queueCreateInfoCount);
    if (err != AP_OK) {
        return err;
    }

    // Specifying used device features
    // FIXME: we'll come back to this later
    // -------------------------------
    VkPhysicalDeviceFeatures deviceFeatures;
    AP_MEM_ZERO(&deviceFeatures, sizeof(VkPhysicalDeviceFeatures));

    // setting up the VkDeviceCreateInfo structure
    // to be used to create the logical device
    VkDeviceCreateInfo createInfo;
    AP_MEM_ZERO(&createInfo, sizeof(VkDeviceCreateInfo));

    createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;  // structure type
    createInfo.pQueueCreateInfos = queueCreateInfos;  // queue creation info
    createInfo.queueCreateInfoCount =
        queueCreateInfoCount;  // number of queue creation infos
    createInfo.pEnabledFeatures = &deviceFeatures;  // device features

    // Vulkan tutorial says:
    // -----------------------------
    // Previous implementations of Vulkan made a distinction between
    // instance and device specific validation layers, but this is no longer
    // the case. That means that the enabledLayerCount and
    // ppEnabledLayerNames fields of VkDeviceCreateInfo are ignored by
    // up-to-date implementations. However, it is still a good idea to set
    // them anyway to be compatible with older implementations:
    if (AP_VK_ENABLE_VALIDATION_LAYERS) {
        // enable validation layers
        apUInt32 layerCount = 0;
        const char* const* layers = NULL;
        ap_vk_layer_getEnabledLayers(&layers, &layerCount);
        createInfo.enabledLayerCount = layerCount;
        createInfo.ppEnabledLayerNames = layers;
    } else {
        createInfo.enabledLayerCount = 0;
    }

    // add the required device extensions
    createInfo.enabledExtensionCount = AP_VK_REQUIRED_DEVICE_EXTENSIONS_COUNT;
    createInfo.ppEnabledExtensionNames = AP_VK_REQUIRED_DEVICE_EXTENSIONS;

    // FINALLY, we create the logical device
    if (vkCreateDevice(g_vk_dev_pdev, &createInfo, NULL, &g_vk_dev_ldev) !=
        VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_FAILED_TO_CREATE_LOGICAL_DEVICE,
                      "vk: failed to create logical device");
    }

    // free the queue creation info structures used to create the logical
    // device these were allocated in ap_vk_dev_createQueueCreateInfo (see:
    // ap_vk_dev_createQueueCreateInfo)
    ap_vk_dev_destroyQueueCreateInfo(queueCreateInfos, queueCreateInfoCount);

    // log the creation of the logical device
    AP_LOG_DEBUG("vk: logical device created successfully");

    return AP_OK;
}

// ---------------------------------------------------------
VkQueue ap_vk_dev_getGraphicsQueue(void) {
    AP_ASSERT(g_vk_dev_init);
    AP_ASSERT(g_vk_dev_ldev != VK_NULL_HANDLE);

    // get the graphics queue
    VkQueue queue;
    vkGetDeviceQueue(g_vk_dev_ldev,
                     g_vk_dev_physicalDeviceInfo.graphicsQueueFamilyIndex, 0,
                     &queue);
    return queue;
}

// ---------------------------------------------------------
VkQueue ap_vk_dev_getPresentationQueue(void) {
    AP_ASSERT(g_vk_dev_init);
    AP_ASSERT(g_vk_dev_ldev != VK_NULL_HANDLE);

    // get the graphics queue
    VkQueue queue;
    vkGetDeviceQueue(g_vk_dev_ldev,
                     g_vk_dev_physicalDeviceInfo.presentationQueueFamilyIndex,
                     0, &queue);

    return queue;
}
