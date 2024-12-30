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
 * vk_command.c
 * ---------------
 * Vulkan: Command buffer management
 */

#include <vulkan/vulkan.h>

// clang-format off
#include "aperture/log.h"
#include "gl/vk/vk_command.h"
// clang-format on

static apMemoryAllocator* g_vk_command_allocator = NULL;  // memory allocator
static apBool g_vk_command_init = false;  // submodule initialized flag
static VkCommandPool g_vk_command_pool = VK_NULL_HANDLE;  // command pool

// ---------------------------------------------------------
apError ap_vk_command_init(apMemoryAllocator* allocator) {
    // Initialize Vulkan command buffer submodule
    AP_LOG_DEBUG("vk: initializing Vulkan command buffer submodule");

    // Set up the memory allocator
    g_vk_command_allocator = allocator;

    // Set initialized flag
    g_vk_command_init = true;

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_command_createCommandPool(VkDevice device,
                                        apUInt32 queueFamilyIndex) {
    AP_ASSERT(g_vk_command_init);
    AP_ASSERT(g_vk_command_allocator);

    VkCommandPoolCreateInfo poolInfo = {0};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;

    // We will be recording a command buffer every frame, so we want to be able
    // to reset and rerecord over it. Thus, we need to set the
    // VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT flag bit for our command
    // pool.
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = queueFamilyIndex;

    AP_LOG_DEBUG("vk: creating command pool, queue family index: %d",
                 queueFamilyIndex);

    // Create the command pool
    if (vkCreateCommandPool(device, &poolInfo, NULL, &g_vk_command_pool) !=
        VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_COMMAND_POOL_CREATE,
                      "vk: failed to create command pool");
    }

    AP_LOG_DEBUG("vk: command pool created successfully");

    return AP_OK;
}

// ---------------------------------------------------------
void ap_vk_command_shutDown(VkDevice device) {
    // Shutdown Vulkan command buffer submodule
    AP_LOG_DEBUG("vk: shutting down Vulkan command buffer submodule");

    // Destroy the command pool
    if (g_vk_command_pool != VK_NULL_HANDLE) {
        vkDestroyCommandPool(device, g_vk_command_pool, NULL);
        g_vk_command_pool = VK_NULL_HANDLE;
    }

    // Reset memory allocator
    g_vk_command_allocator = NULL;

    // Reset initialized flag
    g_vk_command_init = false;
}

// ---------------------------------------------------------
VkCommandPool ap_vk_command_getCommandPool() {
    AP_ASSERT(g_vk_command_init);
    AP_ASSERT(g_vk_command_allocator);
    AP_ASSERT(g_vk_command_pool != VK_NULL_HANDLE);

    return g_vk_command_pool;
}
