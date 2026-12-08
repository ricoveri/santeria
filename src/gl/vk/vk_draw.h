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
    VkPipelineLayout pipelineLayout;       // Layout of graphicsPipeline
    VkRenderPass renderPass;               // Vulkan render pass
    VkExtent2D swapchainExtent;            // Vulkan swapchain extent
    VkFramebuffer* swapchainFramebuffers;  // Vulkan swapchain framebuffers
    VkSwapchainKHR swapchain;              // Vulkan swapchain
    VkSurfaceKHR surface;                  // Vulkan surface
    snPALGraphicsContext* ctx;             // Graphics context
} snVkDrawFrameParams;

/**
 * @struct snVkDrawCallParams
 * @brief Parameters for recording one indexed draw into the open frame.
 */
typedef struct snVkDrawCallParams {
    VkPipelineLayout layout;  // Pipeline layout holding the push range
    VkBuffer vertexBuffer;    // Vertex buffer to draw (snGLVertex)
    VkBuffer indexBuffer;     // Index buffer to draw (uint16)
    snUInt32 indexCount;      // Number of indices to draw
    const void* pushData;     // Push constant data (vertex stage, offset 0)
    snUInt32 pushSize;        // Size of pushData in bytes
} snVkDrawCallParams;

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
 * @brief Begins a frame.
 *
 * Waits for the current frame slot, acquires a swapchain image (recreating
 * the swapchain when needed), begins the command buffer and the render pass,
 * binds the pipeline and the frame slot's descriptor set (set 0), and sets the
 * viewport and scissor.
 *
 * @param params Handles gathered from the other submodules.
 * @return SN_OK when the frame is open. SN_ERR_VK_DRAW_WINDOW_MINIMIZED,
 * SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED or SN_ERR_VK_DRAW_FRAME mean no frame
 * is open: skip drawing and do not call sn_vk_draw_frameEnd.
 */
snError sn_vk_draw_frameBegin(const snVkDrawFrameParams* params);

/**
 * @brief Gets the frame slot of the open frame.
 *
 * Index into the per-frame resources, such as the light UBOs (see
 * sn_vk_uniform_writeLight). Valid between sn_vk_draw_frameBegin and
 * sn_vk_draw_frameEnd.
 *
 * @return The slot, below SN_GL_MAX_FRAMES_IN_FLIGHT.
 */
snUInt32 sn_vk_draw_getCurrentFrame(void);

/**
 * @brief Records one indexed draw into the open frame.
 *
 * Pushes the push constant data (the model matrix) to the vertex stage at
 * offset 0, binds the vertex buffer at binding 0 and the 16-bit index
 * buffer, and records vkCmdDrawIndexed.
 *
 * @param params The draw parameters.
 */
void sn_vk_draw_recordDraw(const snVkDrawCallParams* params);

/**
 * @brief Records push constant data for the vertex stage into the open
 * frame.
 *
 * The data stays in effect for every later draw in the frame until it is
 * overwritten.
 *
 * @param layout The pipeline layout holding the push constant range.
 * @param offset The byte offset in the push constant block.
 * @param size The number of bytes to push.
 * @param data The bytes to push.
 */
void sn_vk_draw_pushConstants(VkPipelineLayout layout, snUInt32 offset,
                              snUInt32 size, const void* data);

/**
 * @brief Ends the open frame: ends the render pass and the command buffer,
 * submits and presents, then advances to the next frame slot.
 *
 * The frame is closed even on failure.
 *
 * @param params Handles gathered from the other submodules.
 * @return SN_OK on success, SN_ERR_VK_COMMAND_BUFFER_REC_END or
 * SN_ERR_VK_DRAW_FRAME on failure.
 */
snError sn_vk_draw_frameEnd(const snVkDrawFrameParams* params);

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

#endif  // !SN_VK_DRAW_H
