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
 * vk_dev.c
 * ---------------
 * Vulkan: Device configuration and management
 */

// clang-format off
#include "gl/vk/vk.h"
#include "gl/vk/vk_dev.h"
// clang-format on

VkPhysicalDevice g_vk_dev_physdev = VK_NULL_HANDLE;  // Vulkan physical device
apMemoryAllocator* g_vk_dev_allocator = NULL;        // memory allocator
apBool g_vk_dev_init = false;  // submodule initialized flag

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
 * @brief Checks if a given Vulkan physical device is suitable for use.
 *
 * This function evaluates whether a Vulkan physical device meets the criteria
 * for suitability. It retrieves and logs the device properties and features,
 * and currently considers a device suitable if it is a discrete GPU and
 * supports geometry shaders.
 *
 * @param device The Vulkan physical device to check.
 * @return apBool True if the device is suitable, false otherwise.
 */
static apBool ap_vk_dev_isPhysicalDeviceSuitable(VkPhysicalDevice device) {
    VkPhysicalDeviceProperties deviceProperties;  // device properties
    VkPhysicalDeviceFeatures deviceFeatures;      // device features

    // get device properties
    vkGetPhysicalDeviceProperties(device, &deviceProperties);

    // log device properties
    AP_LOG_DEBUG("vk: found physical device: %s", deviceProperties.deviceName);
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

    // get device features
    vkGetPhysicalDeviceFeatures(device, &deviceFeatures);

    // at the moment, we are only interested in discrete GPUs
    apBool isDeviceSuitable =
        deviceProperties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU &&
        deviceFeatures.geometryShader;

    AP_LOG_DEBUG("vk: physical device is %s",
                 isDeviceSuitable ? "SUITABLE" : "NOT SUITABLE");

    return isDeviceSuitable;
}

// ---------------------------------------------------------
apError ap_vk_dev_pickPhysicalDevice(VkInstance instance) {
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
        if (ap_vk_dev_isPhysicalDeviceSuitable(devices[i])) {
            g_vk_dev_physdev = devices[i];
            break;
        }
    }

    // free the list of physical devices
    AP_MEM_FREE(g_vk_dev_allocator, devices);

    // no suitable physical device found
    if (g_vk_dev_physdev == VK_NULL_HANDLE) {
        AP_RETURN_ERR(AP_ERR_VK_NO_SUITABLE_PHYSICAL_DEVICE,
                      "no suitable physical device found");
    }

    return AP_OK;  // all good
}

// ---------------------------------------------------------
void ap_vk_dev_shutDown(void) {
    AP_LOG_DEBUG("vk: shutting down Vulkan device submodule");

    // Reset physical device
    g_vk_dev_physdev = VK_NULL_HANDLE;

    // Reset memory allocator
    g_vk_dev_allocator = NULL;

    // Resetr initialized flag
    g_vk_dev_init = false;
}
