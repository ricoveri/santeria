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
 * vk_draw.h
 * ---------------
 * Vulkan: Drawing functions
 * ---------------
 * Ownership:
 * - Draw synchronization primitives (FIXME: subject to change)
 * - Draw command buffer (FIXME: subject to change)
 */

#ifndef SN_VK_DRAW_H
#define SN_VK_DRAW_H

#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
// clang-format on

/**
 * @struct snVkDrawFrameParams
 * @brief Parameters for rendering a frame using Vulkan.
 *
 * This structure holds various parameters required for rendering a frame using
 * Vulkan. It includes the swapchain, the command buffer, and the
 * synchronization primitives.
 */
typedef struct snVkDrawFrameParams {
    VkDevice device;                       // Vulkan logical device
    VkPhysicalDevice physicalDevice;       // Vulkan physical device
    VkQueue graphicsQueue;                 // Vulkan graphics queue
    VkQueue presentQueue;                  // Vulkan presentation queue
    snUInt32 graphicsQueueFamilyIndex;     // Graphics queue family index
    snUInt32 presentQueueFamilyIndex;      // Presentation queue family index
    VkPipeline graphicsPipeline;           // Vulkan graphics pipeline
    VkRenderPass renderPass;               // Vulkan render pass
    VkExtent2D swapchainExtent;            // Vulkan swapchain extent
    VkFramebuffer* swapchainFramebuffers;  // Vulkan swapchain framebuffers
    VkSwapchainKHR swapchain;              // Vulkan swapchain
    VkSurfaceKHR surface;                  // Vulkan surface
    snPALGraphicsContext* ctx;             // Graphics context
    VkBuffer vertexBuffer;                 // Vertex buffer to draw (snGLVertex)
    VkBuffer indexBuffer;                  // Index buffer to draw (uint16)
    snUInt32 indexCount;                   // Number of indices to draw
} snVkDrawFrameParams;

/**
 * @struct snVkRecordCommandBufferParams
 * @brief Parameters for recording a Vulkan command buffer.
 *
 * This structure holds the necessary parameters for recording commands
 * into a Vulkan command buffer.
 * @see ap_vk_command_recordCommandBuffer
 */
typedef struct {
    snUInt32 imageIndex;                   // Index of the swap chain image
    VkRenderPass renderPass;               // The render pass to use
    VkExtent2D swapChainExtent;            // The extent of the swap chain
    VkFramebuffer* swapChainFramebuffers;  // The swap chain framebuffers
    VkPipeline graphicsPipeline;           // The graphics pipeline to use
    VkCommandBuffer commandBuffer;         // The command buffer to record into
    VkBuffer vertexBuffer;                 // Vertex buffer to draw (snGLVertex)
    VkBuffer indexBuffer;                  // Index buffer to draw (uint16)
    snUInt32 indexCount;                   // Number of indices to draw
} snVkRecordCommandBufferParams;

/**
 * @brief Initializes the Vulkan drawing context.
 *
 * This function sets up the necessary resources and state for Vulkan drawing
 * operations.
 *
 * @return Returns an snError code indicating the success or failure of the
 * initialization.
 */
snError sn_vk_draw_init(void);

/**
 * @brief Shuts down the Vulkan drawing operations.
 *
 * This function is responsible for cleaning up and releasing any resources
 * associated with Vulkan drawing operations for the specified device.
 *
 * @param device The Vulkan device to shut down drawing operations for.
 */
void sn_vk_draw_shutDown(VkDevice device);

/**
 * @brief Creates synchronization primitives for Vulkan drawing operations.
 *
 * This function initializes the necessary synchronization primitives required
 * for Vulkan drawing operations on the specified device.
 *
 * @param device The Vulkan device on which to create the synchronization
 * primitives.
 * @return Returns an snError code indicating the success or failure of the
 * operation.
 */
snError sn_vk_draw_createSyncPrimitives(VkDevice device);

/**
 * @brief Renders a single frame using Vulkan.
 *
 * This function is responsible for rendering one frame using the Vulkan API.
 *
 * @param params A pointer to a structure containing the parameters required for
 * rendering the frame.
 */
void sn_vk_draw_renderOneFrame(snVkDrawFrameParams* params);

/**
 * @brief Creates command buffers for Vulkan drawing operations.
 *
 * This function initializes and allocates command buffers from the specified
 * command pool for the given Vulkan device.
 *
 * @param device The Vulkan device to be used for creating command buffers.
 * @param commandPool The command pool from which command buffers will be
 * allocated.
 * @return An error code of type snError indicating the success or failure of
 * the operation.
 */
snError sn_vk_draw_createCommandBuffers(VkDevice device,
                                        VkCommandPool commandPool);

// FIXME: This function is likely very short-lived
// FIXME: it is used to record commands that will be executed by the GPU
// but I don't know at the time of writing whether recording command
// buffers will be done in a more generic way like this one or whether
// there will be more specific functions for recording specific commands
/**
 * @brief Records a command buffer with the specified parameters.
 *
 * This function records a Vulkan command buffer using the parameters provided
 * in the `snVkRecordCommandBufferParams` structure.
 *
 * @param params A pointer to an `snVkRecordCommandBufferParams` structure that
 *               contains the parameters for recording the command buffer.
 *
 * @return An `snError` code indicating the success or failure of the operation.
 */
snError sn_vk_draw_recordCommandBuffer(snVkRecordCommandBufferParams* params);

#endif  // !SN_VK_DRAW_H
