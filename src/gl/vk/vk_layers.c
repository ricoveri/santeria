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
 * vk_layers.c
 * ---------------
 * Vulkan: Layer configuration functions
 */

#include <string.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/log.h"
#include "gl/vk/vk_layers.h"
// clang-format on

// The list of validation layers to enable in Vulkan
const char* const AP_VK_VALIDATION_LAYERS[] = {"VK_LAYER_KHRONOS_validation"};

// The list of validation layers to enable in Vulkan
#define AP_VK_VALIDATION_LAYER_COUNT \
    (sizeof(AP_VK_VALIDATION_LAYERS) / sizeof(AP_VK_VALIDATION_LAYERS[0]))

static snMemoryAllocator* g_vk_layer_allocator = NULL;  // memory allocator
static snBool g_vk_layer_init = false;  // Vulkan extension initialization flag

// ---------------------------------------------------------
snError ap_vk_layer_init(snMemoryAllocator* allocator) {
    // Initialize Vulkan extension submodule
    SN_LOG_DEBUG("vk: initializing Vulkan extension submodule");

    // Set up the memory allocator
    g_vk_layer_allocator = allocator;

    // Set initialization flag
    g_vk_layer_init = true;

    return SN_OK;
}

// ---------------------------------------------------------
void ap_vk_layer_shutDown(void) {
    // Shutdown Vulkan extension submodule
    SN_LOG_DEBUG("vk: shutting down Vulkan layer submodule");

    // Reset memory allocator
    g_vk_layer_allocator = NULL;

    // Reset initialization flag
    g_vk_layer_init = false;
}

/**
 * @brief Checks if all required Vulkan validation layers are supported.
 *
 * This function queries the available Vulkan instance layers and checks if all
 * the layers specified in AP_VK_VALIDATION_LAYERS are supported by the Vulkan
 * implementation. It logs the available layers and whether each required layer
 * is found.
 *
 * @return snBool True if all required validation layers are supported, false
 * otherwise.
 */
static snBool ap_vk_layer_checkLayerSupport(void) {
    // the number of available layers
    snUInt32 availableLayerCount;

    // get the number of available layers only
    vkEnumerateInstanceLayerProperties(&availableLayerCount, NULL);

    // allocate memory for the available layers' list
    VkLayerProperties availableLayers[availableLayerCount];

    // do the same, but now get the available layers' properties into
    // availableLayers
    vkEnumerateInstanceLayerProperties(&availableLayerCount, availableLayers);

    // Next, check if all of the layers in AP_VK_VALIDATION_LAYERS exist in
    // availableLayers
    SN_LOG_DEBUG("vk: checking layers support");
    SN_LOG_DEBUG("vk: available layer(s) count: %u", availableLayerCount);
    for (snUInt32 i = 0; i < AP_VK_VALIDATION_LAYER_COUNT; i++) {
        const char* requiredLayerName = AP_VK_VALIDATION_LAYERS[i];
        snBool requiredLayerFound = false;

#ifdef SN_CONFIG_DEBUG
        SN_LOG_DEBUG("vk: available layer(s):");
        for (snUInt32 j = 0; j < availableLayerCount; j++) {
            SN_LOG_DEBUG("\t>> %s", availableLayers[j].layerName);
        }
#endif
        // check if the required layer is in the available layers
        for (snUInt32 j = 0; j < availableLayerCount; j++) {
            if (strcmp(requiredLayerName, availableLayers[j].layerName) == 0) {
                SN_LOG_DEBUG("vk: required layer found: %s", requiredLayerName);
                requiredLayerFound = true;
                break;
            }
        }

        // at this point we know that at
        // least one of the required layers was not found
        if (!requiredLayerFound) {
            return false;
        }
    }

    return true;
}

// ---------------------------------------------------------
snError ap_vk_layer_getEnabledLayers(const char* const** layers,
                                     snUInt32* layerCount) {
    SN_ASSERT(layers != NULL);
    SN_ASSERT(layerCount != NULL);

    if (!ap_vk_layer_checkLayerSupport()) {
        SN_RETURN_ERR(SN_ERR_VK_VALIDATION_LAYERS_UNAVAILABLE,
                      "vk: layers requested, but not available!");
    }

    // return the enabled layers
    *layers = AP_VK_VALIDATION_LAYERS;
    *layerCount = AP_VK_VALIDATION_LAYER_COUNT;

    return SN_OK;
}
