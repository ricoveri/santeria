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
 * vk_pipeline.h
 * ---------------
 * Vulkan: Graphics pipeline implementation
 * ---------------
 * Ownership:
 * - A Vulkan graphics pipeline
 * - A vulkan pipeline layout
 * - A Vulkan render pass
 * - A collection of Vulkan framebuffers
 * - Shader modules (vertex and fragment)
 */

#ifndef AP_VK_PIPELINE_H
#define AP_VK_PIPELINE_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/memory/memory.h"
#include "aperture/error.h"
#include "gl/vk/vk.h"
// clang-format on

/**
 * @brief Parameters for creating Vulkan framebuffers in the pipeline.
 *
 * This structure contains the necessary parameters to create framebuffers
 * for a Vulkan pipeline, including the logical device, swap chain image views,
 * the number of swap chain images, and the swap chain extent.
 */
typedef struct apVkPipelineCreateFramebuffersParams {
    VkDevice logicalDevice;
    VkImageView* swapChainImageViews;
    apUInt32 swapChainImageCount;
    VkExtent2D swapChainExtent;
} apVkPipelineCreateFramebuffersParams;

/**
 * @brief Initializes the Vulkan pipeline submodule.
 *
 * This function initializes the Vulkan pipeline submodule, setting up the
 * memory allocator for the submodule.
 *
 * @param allocator The memory allocator to use for the pipeline submodule.
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_vk_pipeline_init(apMemoryAllocator* allocator);

/**
 * @brief Creates a Vulkan graphics pipeline.
 *
 * This function initializes and creates a Vulkan graphics pipeline using the
 * specified device, swap chain extent, and swap chain image format.
 *
 * @param device The Vulkan device to use for creating the graphics pipeline.
 * @param swapChainExtent The extent (width and height) of the swap chain
 * images.
 * @param swapChainImageFormat The format of the swap chain images.
 *
 * @return An error code of type apError indicating the success or failure of
 * the pipeline creation.
 */
apError ap_vk_pipeline_createGraphicsPipeline(VkDevice device,
                                              VkExtent2D swapChainExtent,
                                              VkFormat swapChainImageFormat);

/**
 * @brief Shuts down the Vulkan pipeline.
 *
 * This function is responsible for cleaning up and releasing any resources
 * associated with the Vulkan pipeline for the given device.
 *
 * @param device The Vulkan device whose pipeline is to be shut down.
 */
void ap_vk_pipeline_shutDown(VkDevice device);

/**
 * @brief Creates Vulkan framebuffers for the given pipeline.
 *
 * This function initializes and creates framebuffers based on the provided
 * parameters. It is a part of the Vulkan pipeline creation process.
 *
 * @param params A pointer to a structure containing the parameters required
 *               for creating the framebuffers.
 * @return Returns an error code of type apError indicating the success or
 *         failure of the framebuffer creation process.
 */
apError ap_vk_pipeline_createFramebuffers(
    apVkPipelineCreateFramebuffersParams* params);

/**
 * @brief Retrieves the Vulkan render pass.
 *
 * This function returns the Vulkan render pass used in the pipeline.
 *
 * @return VkRenderPass The Vulkan render pass.
 */
VkRenderPass ap_vk_pipeline_getRenderPass(void);

/**
 * @brief Retrieves the framebuffers associated with the Vulkan pipeline.
 *
 * This function returns a pointer to an array of VkFramebuffer objects that are
 * used in the Vulkan pipeline. The framebuffers are essential for rendering
 * operations as they represent the collection of attachments that a render pass
 * instance uses.
 *
 * @return VkFramebuffer* Pointer to the array of framebuffers.
 */
VkFramebuffer* ap_vk_pipeline_getFramebuffers(void);

/**
 * @brief Retrieves the Vulkan graphics pipeline.
 *
 * This function returns a handle to the Vulkan graphics pipeline that is used
 * for rendering graphics. The returned pipeline can be used to configure the
 * graphics pipeline state and to bind it for rendering operations.
 *
 * @return VkPipeline Handle to the Vulkan graphics pipeline.
 */
VkPipeline ap_vk_pipeline_getGraphicsPipeline(void);

#endif  // !AP_VK_PIPELINE_H
