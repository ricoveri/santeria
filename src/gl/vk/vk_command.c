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

// clang-format off
#include "gl/vk/vk.h"
#include "gl/vk/vk_command.h"
// clang-format on

static apMemoryAllocator* g_vk_command_allocator = NULL;  // memory allocator
static apBool g_vk_command_init = false;  // submodule initialized flag
static VkCommandPool g_vk_command_pool = VK_NULL_HANDLE;      // command pool
static VkCommandBuffer g_vk_command_buffer = VK_NULL_HANDLE;  // command buffer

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
apError ap_vk_command_createCommandBuffer(VkDevice device) {
    AP_ASSERT(g_vk_command_init);
    AP_ASSERT(g_vk_command_allocator);
    AP_ASSERT(g_vk_command_pool != VK_NULL_HANDLE);

    // This structure is used to allocate command buffers
    // from the command pool set in g_vk_command_pool
    VkCommandBufferAllocateInfo allocInfo = {0};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = g_vk_command_pool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = 1;

    // Allocate the command buffer
    // The command buffer is allocated from the command pool
    if (vkAllocateCommandBuffers(device, &allocInfo, &g_vk_command_buffer) !=
        VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_COMMAND_BUFFER_CREATE,
                      "vk: failed to allocate command buffer");
    }

    AP_LOG_DEBUG("vk: command buffer allocated successfully");

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_recordCommandBuffer(apVkRecordCommandBufferParams* params) {
    // sanity checks
    AP_ASSERT(g_vk_command_init);
    AP_ASSERT(g_vk_command_allocator);
    AP_ASSERT(g_vk_command_pool != VK_NULL_HANDLE);
    AP_ASSERT(g_vk_command_buffer != VK_NULL_HANDLE);

    // In short:
    // This is a command buffer
    // Its job is to record commands that will be executed
    // by the GPU when the command buffer is submitted to a queue

    // NOTE: very likely this code will be short-lived
    // as command buffers and their use will greatly depend
    // on how the engine will be structured and especially
    // on how the rendering API will be implemented
    // but for now, this will do

    // -- Begin recording the command buffer
    VkCommandBufferBeginInfo beginInfo = {0};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(g_vk_command_buffer, &beginInfo) != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_COMMAND_BUFFER_REC_BEGIN,
                      "vk: failed to begin recording command buffer");
    }

    // Begin the render pass
    // Drawing starts by beginning the render pass with vkCmdBeginRenderPass
    VkRenderPassBeginInfo renderPassInfo = {0};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = params->renderPass;
    renderPassInfo.framebuffer =
        params->swapChainFramebuffers[params->imageIndex];

    // The next two parameters define the size of the render area.
    renderPassInfo.renderArea.offset.x = 0;
    renderPassInfo.renderArea.offset.y = 0;
    renderPassInfo.renderArea.extent = params->swapChainExtent;

    VkClearValue clearColor = {{{0.0F, 0.0F, 0.0F, 1.0F}}};
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearColor;

    vkCmdBeginRenderPass(g_vk_command_buffer, &renderPassInfo,
                         VK_SUBPASS_CONTENTS_INLINE);

    // Bind the graphics pipeline
    vkCmdBindPipeline(g_vk_command_buffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      params->graphicsPipeline);

    // Set the viewport
    VkViewport viewport = {0};
    viewport.x = 0.0F;
    viewport.y = 0.0F;
    viewport.width = (float)(params->swapChainExtent.width);
    viewport.height = (float)(params->swapChainExtent.height);
    viewport.minDepth = 0.0F;
    viewport.maxDepth = 1.0F;
    vkCmdSetViewport(g_vk_command_buffer, 0, 1, &viewport);

    // Set the scissor
    VkRect2D scissor = {0};
    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent = params->swapChainExtent;
    vkCmdSetScissor(g_vk_command_buffer, 0, 1, &scissor);

    // Actually, draw!
    vkCmdDraw(g_vk_command_buffer, 3, 1, 0, 0);

    // End the render pass
    vkCmdEndRenderPass(g_vk_command_buffer);

    // -- End recording the command buffer
    if (vkEndCommandBuffer(g_vk_command_buffer) != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_COMMAND_BUFFER_REC_END,
                      "vk: failed to record command buffer");
    }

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
