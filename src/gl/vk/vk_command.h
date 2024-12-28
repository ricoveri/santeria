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
 * vk_command.h
 * ---------------
 * Vulkan: Command buffer management
 * ---------------
 * Ownership:
 * - A Vulkan command pool
 */

#ifndef AP_VK_COMMAND_H
#define AP_VK_COMMAND_H

// clang-format off
#include "gl/vk/vk.h"
#include "aperture/prereqs.h"
#include "aperture/types.h"
#include "aperture/error.h"
#include "aperture/memory/memory.h"
// clang-format on

/**
 * @struct apVkRecordCommandBufferParams
 * @brief Parameters for recording a Vulkan command buffer.
 *
 * This structure holds the necessary parameters for recording commands
 * into a Vulkan command buffer.
 * @see ap_vk_command_recordCommandBuffer
 */
typedef struct {
    apUInt32 imageIndex;                   // Index of the swap chain image
    VkRenderPass renderPass;               // The render pass to use
    VkExtent2D swapChainExtent;            // The extent of the swap chain
    VkFramebuffer* swapChainFramebuffers;  // The swap chain framebuffers
    VkPipeline graphicsPipeline;           // The graphics pipeline to use
    VkCommandBuffer commandBuffer;         // The command buffer to record into
} apVkRecordCommandBufferParams;

/**
 * @brief Initializes the Vulkan command buffer submodule.
 *
 * This function initializes the Vulkan command buffer submodule by setting up
 * the memory allocator and setting the initialization flag.
 *
 * @param allocator The memory allocator to be used by the Vulkan command buffer
 * submodule.
 * @return apError Error code indicating the success or failure of the
 * operation.
 */
apError ap_vk_command_init(apMemoryAllocator* allocator);

/**
 * @brief Shuts down the Vulkan command buffer submodule.
 *
 * @param device The Vulkan device to shut down the command buffer submodule
 *
 * for. This function shuts down the Vulkan command buffer submodule by
 * resetting the memory allocator and the initialization flag.
 */
void ap_vk_command_shutDown(VkDevice device);

/**
 * @brief Creates a Vulkan command pool.
 *
 * This function creates a Vulkan command pool for the specified device and
 * graphics queue family index.
 *
 * @param device The Vulkan device to create the command pool for.
 * @param queueFamilyIndex The index of the graphics queue family.
 * @return An error code of type apError indicating the success or failure of
 * the command pool creation.
 */
apError ap_vk_command_createCommandPool(VkDevice device,
                                        apUInt32 queueFamilyIndex);

/**
 * @brief Creates a Vulkan command buffer.
 *
 * This function initializes and creates a command buffer for the specified
 * Vulkan device.
 *
 * @param device The Vulkan device for which the command buffer is to be
 * created.
 * @param commandBuffer A pointer to a VkCommandBuffer where the created command
 * @return Returns an apError code indicating the success or failure of the
 * command buffer creation.
 */
apError ap_vk_command_createCommandBuffer(VkDevice device,
                                          VkCommandBuffer* commandBuffer);

// FIXME: This function is likely very short-lived
// FIXME: it is used to record commands that will be executed by the GPU
// but I don't know at the time of writing whether recording command
// buffers will be done in a more generic way like this one or whether
// there will be more specific functions for recording specific commands
/**
 * @brief Records a command buffer with the specified parameters.
 *
 * This function records a Vulkan command buffer using the parameters provided
 * in the `apVkRecordCommandBufferParams` structure.
 *
 * @param params A pointer to an `apVkRecordCommandBufferParams` structure that
 *               contains the parameters for recording the command buffer.
 *
 * @return An `apError` code indicating the success or failure of the operation.
 */
apError ap_vk_command_recordCommandBuffer(
    apVkRecordCommandBufferParams* params);

#endif  // !AP_VK_COMMAND_H
