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

#ifndef SN_VK_PIPELINE_H
#define SN_VK_PIPELINE_H

#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
// clang-format on

/**
 * @brief Push constant block layout, shared by the pipeline layout, the draw
 * code and `shader.vert` (`layout(push_constant) uniform PushConstants`).
 *
 * `model` (an snMat4f) sits at offset 0 and is pushed by every draw;
 * `viewProj` sits at offset 64 and is pushed once per frame or camera
 * change. 128 bytes in total, the minimum every device guarantees.
 */
enum {
    SN_VK_PUSH_MODEL_OFFSET = 0,      // mat4 model
    SN_VK_PUSH_VIEWPROJ_OFFSET = 64,  // mat4 viewProj
    SN_VK_PUSH_SIZE = 128,            // size of the whole block
};

/**
 * @brief Initializes the Vulkan pipeline submodule.
 *
 * This function initializes the Vulkan pipeline submodule, setting up the
 * memory allocator for the submodule.
 *
 * @param allocator The memory allocator to use for the pipeline submodule.
 * @return An error code indicating the success or failure of the operation.
 */
snError sn_vk_pipeline_init(snMemoryAllocator* allocator);

/**
 * @brief Creates a Vulkan graphics pipeline.
 *
 * This function initializes and creates a Vulkan graphics pipeline using the
 * specified device, swap chain extent, swap chain image format and depth
 * format. The render pass it creates has two attachments: 0 = color (swap
 * chain format), 1 = depth (depthFormat), and the pipeline depth-tests with
 * VK_COMPARE_OP_LESS and writes depth.
 *
 * @param device The Vulkan device to use for creating the graphics pipeline.
 * @param swapChainExtent The extent (width and height) of the swap chain
 * images.
 * @param swapChainImageFormat The format of the swap chain images.
 * @param depthFormat The depth attachment format (see
 * sn_vk_swap_chooseDepthFormat).
 * @param setLayout The layout of descriptor set 0 (see
 * sn_vk_uniform_getSetLayout); the pipeline layout is built from it.
 *
 * @return An error code of type snError indicating the success or failure of
 * the pipeline creation.
 */
snError sn_vk_pipeline_createGraphicsPipeline(VkDevice device,
                                              VkExtent2D swapChainExtent,
                                              VkFormat swapChainImageFormat,
                                              VkFormat depthFormat,
                                              VkDescriptorSetLayout setLayout);

/**
 * @brief Shuts down the Vulkan pipeline.
 *
 * This function is responsible for cleaning up and releasing any resources
 * associated with the Vulkan pipeline for the given device.
 *
 * @param device The Vulkan device whose pipeline is to be shut down.
 */
void sn_vk_pipeline_shutDown(VkDevice device);

/**
 * @brief Retrieves the Vulkan render pass.
 *
 * This function returns the Vulkan render pass used in the pipeline.
 *
 * @return VkRenderPass The Vulkan render pass.
 */
VkRenderPass sn_vk_pipeline_getRenderPass(void);

/**
 * @brief Retrieves the Vulkan graphics pipeline.
 *
 * This function returns a handle to the Vulkan graphics pipeline that is used
 * for rendering graphics. The returned pipeline can be used to configure the
 * graphics pipeline state and to bind it for rendering operations.
 *
 * @return VkPipeline Handle to the Vulkan graphics pipeline.
 */
VkPipeline sn_vk_pipeline_getGraphicsPipeline(void);

/**
 * @brief Retrieves the Vulkan pipeline layout.
 *
 * The layout holds descriptor set 0 (the light UBO, fragment stage) and one
 * push constant range of SN_VK_PUSH_SIZE bytes for the vertex stage (see
 * SN_VK_PUSH_*).
 *
 * @return VkPipelineLayout The pipeline layout.
 */
VkPipelineLayout sn_vk_pipeline_getLayout(void);

#endif  // !SN_VK_PIPELINE_H
