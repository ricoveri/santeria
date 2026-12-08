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
 * vk_draw.c
 * ---------------
 * Vulkan: Drawing functions
 */

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/log.h"
#include "santeria/limits.h"
#include "pal/pal_internal.h"
#include "gl/vk/vk_draw.h"
#include "gl/vk/vk_pipeline.h"
#include "gl/vk/vk_swapchain.h"
#include "gl/vk/vk_uniform.h"
// clang-format on

// Drawing submodule initialization flag
static snBool g_vk_draw_init = false;

// Flag to indicate that the framebuffer has been resized
// This is used to recreate the swap chain when the window is resized
// see: ap_vk_draw_windowResizeCallback
// see: ap_vk_draw_acquireNextImageFromSwapChain
// see: sn_vk_draw_frameBegin
// see: sn_vk_init
static snBool g_vk_draw_framebufferResized = false;

/**
 * @brief A global boolean variable indicating whether the Vulkan draw window is
 * minimized.
 *
 * This variable is used to track the minimized state of the Vulkan draw window.
 * It is initialized to false, meaning the window is not minimized by default.
 */
static snBool g_vk_draw_windowMinimized = false;

// Drawing synchronization primitives
// -------------------------------
// We'll need one semaphore to signal that an image has been acquired from
// the swapchain and is ready for rendering, another one to signal that
// rendering has finished and presentation can happen, and a fence to make
// sure only one frame is rendering at a time.

// these semaphores is signaled when an image has been acquired from the
// swapchain
static VkSemaphore
    g_vk_draw_imageAvailableSemaphores[SN_GL_MAX_FRAMES_IN_FLIGHT] = {
        VK_NULL_HANDLE, VK_NULL_HANDLE};

// these semaphores is signaled when rendering has finished and presentation can
// happen
// NOTE: these are indexed by swapchain image, not by frame in flight. The
// presentation engine may still hold the semaphore of an image after a later
// frame has been submitted, so a semaphore can only be reused once its image
// has been re-acquired.
// see:
// https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html
static VkSemaphore
    g_vk_draw_renderFinishedSemaphores[SN_GL_MAX_SWAPCHAIN_IMAGES] = {
        VK_NULL_HANDLE};

// these fences is used to make sure only one frame is rendering at a time
static VkFence g_vk_draw_inFlightFences[SN_GL_MAX_FRAMES_IN_FLIGHT] = {
    VK_NULL_HANDLE, VK_NULL_HANDLE};

// Command buffer used for drawing
// NOTE: I'm not entirely sure if this is going to be the
// way rendering is going to be in this engine, we'll see about it
static VkCommandBuffer g_vk_draw_commandBuffers[SN_GL_MAX_FRAMES_IN_FLIGHT] = {
    VK_NULL_HANDLE, VK_NULL_HANDLE};

// Frame slot (index into the per-frame arrays above) used by the next frame
static snUInt32 g_vk_draw_currentFrame = 0;

// Swapchain image acquired by the open frame
static snUInt32 g_vk_draw_imageIndex = 0;

// True between a successful sn_vk_draw_frameBegin and sn_vk_draw_frameEnd
static snBool g_vk_draw_frameOpen = false;
/**
 * @brief Creates synchronization primitives for Vulkan drawing operations.
 *
 * This function creates semaphores and a fence to synchronize rendering and
 * presentation in a Vulkan application. It ensures that only one frame is
 * rendered at a time and that rendering and presentation operations are
 * properly synchronized.
 *
 * @return snError Returns SN_OK on success, or an appropriate error code on
 * failure.
 *
 * @note This function asserts that the Vulkan instance and logical device are
 * valid. It also initializes the semaphores and fence in the signaled state to
 * prevent the first frame from getting stuck.
 *
 * @see
 * https://vulkan-tutorial.com/Drawing_a_triangle/Drawing/Rendering_and_presentation
 * @see ap_vk_drawOneFrame
 */
snError sn_vk_draw_createSyncPrimitives(VkDevice device) {
    SN_ASSERT(g_vk_draw_init);
    SN_ASSERT(device != VK_NULL_HANDLE);

    // Create semaphores for drawing synchronization
    // see:
    // https://vulkan-tutorial.com/Drawing_a_triangle/Drawing/Rendering_and_presentation
    // see: sn_vk_draw_frameBegin

    // Create semaphores for drawing synchronization
    // These are used to synchronize rendering and presentation
    VkSemaphoreCreateInfo semaphoreInfo = {0};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    for (snUInt32 i = 0; i < SN_GL_MAX_FRAMES_IN_FLIGHT; ++i) {
        if (vkCreateSemaphore(device, &semaphoreInfo, NULL,
                              &g_vk_draw_imageAvailableSemaphores[i]) !=
            VK_SUCCESS) {
            SN_RETURN_ERR(SN_ERR_VK_SYNC_PRIMITIVES_CREATE,
                          "vk: error creating semaphores");
        }
    }

    // One render-finished semaphore per swapchain image
    for (snUInt32 i = 0; i < SN_GL_MAX_SWAPCHAIN_IMAGES; ++i) {
        if (vkCreateSemaphore(device, &semaphoreInfo, NULL,
                              &g_vk_draw_renderFinishedSemaphores[i]) !=
            VK_SUCCESS) {
            SN_RETURN_ERR(SN_ERR_VK_SYNC_PRIMITIVES_CREATE,
                          "vk: error creating semaphores");
        }
    }

    // Create fence to make sure only one frame is rendering at a time
    VkFenceCreateInfo fenceInfo = {0};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;

    // This will create fences in the signaled state so that our first
    // frame won't get stuck waiting for the fence.
    // see: ap_vk_drawOneFrame
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (snUInt32 i = 0; i < SN_GL_MAX_FRAMES_IN_FLIGHT; i++) {
        if (vkCreateFence(device, &fenceInfo, NULL,
                          &g_vk_draw_inFlightFences[i]) != VK_SUCCESS) {
            SN_RETURN_ERR(SN_ERR_VK_SYNC_PRIMITIVES_CREATE,
                          "vk: error creating fences");
        }
    }

    SN_LOG_DEBUG("vk: draw synchronization primitives created successfully");
    return SN_OK;
}

/**
 * @brief Destroys Vulkan draw synchronization primitives.
 *
 * This function destroys the semaphores and fence used for synchronizing
 * image availability and rendering completion in Vulkan. It ensures that
 * the Vulkan instance and logical device are valid before proceeding with
 * the destruction of these synchronization primitives.
 */
static void sn_vk_draw_destroySyncPrimitives(VkDevice device) {
    if (device) {
        for (snUInt32 i = 0; i < SN_GL_MAX_FRAMES_IN_FLIGHT; i++) {
            // Destroy semaphores
            if (g_vk_draw_imageAvailableSemaphores[i] != VK_NULL_HANDLE) {
                vkDestroySemaphore(device,
                                   g_vk_draw_imageAvailableSemaphores[i], NULL);
            }

            // Destroy fences
            if (g_vk_draw_inFlightFences[i] != VK_NULL_HANDLE) {
                vkDestroyFence(device, g_vk_draw_inFlightFences[i], NULL);
            }
        }

        for (snUInt32 i = 0; i < SN_GL_MAX_SWAPCHAIN_IMAGES; i++) {
            if (g_vk_draw_renderFinishedSemaphores[i] != VK_NULL_HANDLE) {
                vkDestroySemaphore(device,
                                   g_vk_draw_renderFinishedSemaphores[i], NULL);
                g_vk_draw_renderFinishedSemaphores[i] = VK_NULL_HANDLE;
            }
        }
    }

    SN_LOG_DEBUG("vk: draw synchronization primitives destroyed successfully");
}

/**
 * @brief Parameters for submitting a command buffer to a Vulkan queue.
 */
typedef struct {
    VkQueue graphicsQueue;         /**< The graphics queue. */
    VkCommandBuffer commandBuffer; /**< The command buffer to submit. */
    VkSemaphore waitSemaphore; /**< Semaphore to wait on before queue submission
                                  batch execution. */
    VkSemaphore signalSemaphore; /**< Semaphore to signal per each queue
                                    submission batch after execution. */
    VkFence signalFence; /**< Fence to signal when all submitted command buffers
                            have completed execution. */
} snVkSubmitCommandBufferParams;

/**
 * @brief Submits a command buffer to the graphics queue for execution.
 *
 * This function prepares and submits a Vulkan command buffer to the specified
 * graphics queue. It sets up the necessary synchronization primitives, such as
 * semaphores and fences, to ensure proper execution order and resource
 * availability.
 *
 * @param params A pointer to a structure containing the parameters required for
 *               submitting the command buffer. This includes the command buffer
 *               itself, semaphores for synchronization, and the graphics queue.
 *
 * @return Returns SN_OK on successful submission, or an error code if the
 *         submission fails.
 */
static snError sn_vk_draw_submitCommandBuffer(
    snVkSubmitCommandBufferParams* params) {
    VkSubmitInfo submitInfo = {0};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

    // The first two parameters specify which semaphores to wait on before
    // execution begins
    VkSemaphore waitSemaphores[] = {params->waitSemaphore};
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.waitSemaphoreCount = 1;

    // We want to wait with writing colors to the image until it's available, so
    // we're specifying the stage of the graphics pipeline that writes to the
    // color attachment. That means that theoretically the implementation can
    // already start executing our vertex shader and such while the image is not
    // yet available.
    VkPipelineStageFlags waitStages[] = {
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    submitInfo.pWaitDstStageMask = waitStages;

    // The next two parameters specify which command buffers to actually submit
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &params->commandBuffer;

    // The last two parameters specify which semaphores to signal once the
    // command buffer has finished execution
    VkSemaphore signalSemaphores[] = {params->signalSemaphore};
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    // Submit the command buffer to the graphics queue
    // The graphics queue is the one that is capable of executing the command
    // buffer
    if (vkQueueSubmit(params->graphicsQueue, 1, &submitInfo,
                      params->signalFence) != VK_SUCCESS) {
        SN_RETURN_ERR(SN_ERR_VK_DRAW_FRAME,
                      "vk: failed to submit draw command buffer");
    }

    return SN_OK;
}

/**
 * @brief Parameters for presenting an image using Vulkan.
 *
 * This structure contains the necessary parameters to present an image
 * using Vulkan's presentation mechanism.
 */
typedef struct {
    VkQueue presentQueue;      /**< The present queue */
    VkSwapchainKHR swapchain;  /**< The swapchain */
    uint32_t imageIndex;       /**< The index of the image to present */
    VkSemaphore waitSemaphore; /**< Semaphore to wait on before presentation can
                                  happen */
} snVkPresentImageParams;

/**
 * @brief Presents a swapchain image to the display.
 *
 * This function handles the presentation of a rendered image to the swapchain.
 * It waits for the rendering to complete by waiting on the specified semaphore,
 * and then presents the image to the swapchain.
 *
 * @param params A pointer to an apVkPresentImageParams structure containing
 *               the parameters needed for presenting the image.
 *               - waitSemaphore: The semaphore to wait on before presentation.
 *               - swapchain: The swapchain to present the image to.
 *               - imageIndex: The index of the image to present.
 *               - presentQueue: The queue used for presentation.
 *
 * @return Returns SN_OK on success, or an appropriate error code on failure.
 */
static snError sn_vk_draw_presentSwapchainImage(
    snVkPresentImageParams* params) {
    // This semaphore is signaled when rendering is finished
    VkSemaphore waitSemaphores[] = {params->waitSemaphore};

    VkPresentInfoKHR presentInfo = {0};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

    // The first parameter specifies which semaphores to wait on before
    // presentation can happen
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = waitSemaphores;

    // The next parameters specify the swap chains to present images to
    // and the index of the image to present
    VkSwapchainKHR swapChains[] = {params->swapchain};
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapChains;
    presentInfo.pImageIndices = &params->imageIndex;

    // The last parameter is an array of VkResult values to check for every
    // swap chain if presentation was successful
    // It's not necessary to check for success every time, but it's good
    // practice to do so if needed be
    presentInfo.pResults = NULL;  // Optional

    // Present the swap chain image ()
    // The presentation queue is the one that is capable of presenting the image
    // !!!!!! FUCKING FINALLY !!!!!! :D
    VkResult result = vkQueuePresentKHR(params->presentQueue, &presentInfo);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
        // The swap chain no longer matches the surface: recreate it before
        // the next frame
        g_vk_draw_framebufferResized = true;
    } else if (result != VK_SUCCESS) {
        SN_RETURN_ERR(SN_ERR_VK_DRAW_FRAME, "vk: failed to present swap chain");
    }
    return SN_OK;
}

/**
 * @brief Parameters for acquiring the next image in a Vulkan swapchain.
 *
 * This structure contains the necessary parameters to acquire the next image
 * from a Vulkan swapchain. It includes the Vulkan device, the swapchain, a
 * semaphore to signal when the image is available, and optional parameters
 * for recreating the swapchain if needed.
 *
 * @param device The Vulkan device associated with the swapchain.
 * @param swapchain The Vulkan swapchain from which to acquire the next image.
 * @param signalSemaphore A semaphore that will be signaled when the image is
 * available.
 * @param swapchainRecreateParams Optional parameters for recreating the
 * swapchain.
 */
typedef struct {
    VkDevice device;
    VkSwapchainKHR swapchain;
    VkSemaphore signalSemaphore;
    snVkSwapChainRecreateParams* swapchainRecreateParams;
} snVkAcquireNextImageParams;

/**
 * @brief Acquires the next image from the Vulkan swap chain.
 *
 * This function wraps the Vulkan function `vkAcquireNextImageKHR` to acquire
 * the next available image from the swap chain. If the swap chain is out of
 * date (e.g., due to a window resize), it attempts to recreate the swap chain.
 *
 * @param params A pointer to a structure containing parameters required for
 *               acquiring the next image, including the Vulkan device, swap
 *               chain, semaphore, and swap chain recreation parameters.
 * @param imageIndex A pointer to a variable where the index of the acquired
 *                   image will be stored.
 * @return Returns `SN_OK` on success, or an appropriate error code on failure.
 */
static snError sn_vk_draw_acquireNextImageFromSwapChain(
    snVkAcquireNextImageParams* params, snUInt32* imageIndex) {
    // A pending resize is handled before acquiring: a successful acquire
    // signals the semaphore, and abandoning the frame afterwards would leave
    // it signaled for the next acquire. A failed acquire leaves it unsignaled.
    VkResult result = VK_SUCCESS;
    if (!g_vk_draw_framebufferResized) {
        result = vkAcquireNextImageKHR(params->device, params->swapchain,
                                       UINT64_MAX, params->signalSemaphore,
                                       VK_NULL_HANDLE, imageIndex);
    }

    // note: VK_SUBOPTIMAL_KHR still acquired an image, so the frame goes on
    // and the swap chain is recreated once presentation reports it
    if (result == VK_ERROR_OUT_OF_DATE_KHR || g_vk_draw_framebufferResized) {
        // The swap chain has become incompatible with the surface and can no
        // longer be used for rendering. Usually happens after a window resize.

        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            SN_LOG_WARN("vk: swap chain out of date (%s), recreating...",
                        string_VkResult(result));
        } else {
            SN_LOG_WARN("vk: window resized, recreating swap chain...");
        }

        // Reset the flag
        g_vk_draw_framebufferResized = false;

        // Recreate the swap chain
        snError err =
            sn_vk_swap_recreateSwapChain(params->swapchainRecreateParams);
        if (err != SN_OK) {
            SN_RETURN_ERR(SN_ERR_VK_DRAW_FRAME,
                          "vk: draw: failed to recreate swap chain");
        }

        // inform that the swap chain has been recreated
        SN_RETURN_ERR(SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED,
                      "vk: draw: swap chain recreated");
    }

    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        // Something went wrong
        SN_RETURN_ERR(SN_ERR_VK_DRAW_FRAME,
                      "vk: draw: failed to acquire next image from swap chain");
    }

    return SN_OK;
}

/**
 * @brief Begins recording the frame's command buffer: render pass, pipeline,
 * viewport and scissor.
 *
 * @param params Handles gathered from the other submodules.
 * @param commandBuffer The command buffer of the current frame slot.
 * @return SN_OK, or SN_ERR_VK_COMMAND_BUFFER_REC_BEGIN.
 */
static snError sn_vk_draw_beginRecording(const snVkDrawFrameParams* params,
                                         VkCommandBuffer commandBuffer) {
    // -- Begin recording the command buffer
    VkCommandBufferBeginInfo beginInfo = {0};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
        SN_RETURN_ERR(SN_ERR_VK_COMMAND_BUFFER_REC_BEGIN,
                      "vk: failed to begin recording command buffer");
    }

    // Begin the render pass
    // Drawing starts by beginning the render pass with vkCmdBeginRenderPass
    VkRenderPassBeginInfo renderPassInfo = {0};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = params->renderPass;
    renderPassInfo.framebuffer =
        params->swapchainFramebuffers[g_vk_draw_imageIndex];

    // The next two parameters define the size of the render area.
    renderPassInfo.renderArea.offset.x = 0;
    renderPassInfo.renderArea.offset.y = 0;
    renderPassInfo.renderArea.extent = params->swapchainExtent;

    // One clear value per render pass attachment, in attachment order:
    // 0 = color (black), 1 = depth (1.0, the far plane; stencil unused)
    VkClearValue clearValues[2] = {0};
    clearValues[0].color = (VkClearColorValue){{0.0F, 0.0F, 0.0F, 1.0F}};
    clearValues[1].depthStencil = (VkClearDepthStencilValue){1.0F, 0};
    renderPassInfo.clearValueCount =
        (snUInt32)(sizeof(clearValues) / sizeof(clearValues[0]));
    renderPassInfo.pClearValues = clearValues;

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo,
                         VK_SUBPASS_CONTENTS_INLINE);

    // Bind the graphics pipeline
    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      params->graphicsPipeline);

    // Bind this frame slot's descriptor set (set 0: the light UBO)
    VkDescriptorSet lightSet = sn_vk_uniform_getSet(g_vk_draw_currentFrame);
    vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            params->pipelineLayout, 0, 1, &lightSet, 0, NULL);

    // Set the viewport
    VkViewport viewport = {0};
    viewport.x = 0.0F;
    viewport.y = 0.0F;
    viewport.width = (float)(params->swapchainExtent.width);
    viewport.height = (float)(params->swapchainExtent.height);
    viewport.minDepth = 0.0F;
    viewport.maxDepth = 1.0F;
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

    // Set the scissor
    VkRect2D scissor = {0};
    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent = params->swapchainExtent;
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

    return SN_OK;
}

// ---------------------------------------------------------
snError sn_vk_draw_frameBegin(const snVkDrawFrameParams* params) {
    // sanity checks
    SN_ASSERT(g_vk_draw_init);
    SN_ASSERT(!g_vk_draw_frameOpen);
    SN_ASSERT(params);
    SN_ASSERT(params->device != VK_NULL_HANDLE);
    SN_ASSERT(params->physicalDevice != VK_NULL_HANDLE);
    SN_ASSERT(params->swapchain != VK_NULL_HANDLE);
    SN_ASSERT(params->graphicsPipeline != VK_NULL_HANDLE);
    SN_ASSERT(params->renderPass != VK_NULL_HANDLE);
    SN_ASSERT(params->swapchainExtent.width > 0);
    SN_ASSERT(params->swapchainExtent.height > 0);
    SN_ASSERT(params->swapchainFramebuffers != NULL);
    SN_ASSERT(params->surface != VK_NULL_HANDLE);
    SN_ASSERT(params->ctx != NULL);

    // don't bother rendering if the window is minimized
    if (g_vk_draw_windowMinimized) {
        SN_RETURN_ERR(SN_ERR_VK_DRAW_WINDOW_MINIMIZED,
                      "vk: draw: window minimized, frame skipped");
    }

    snUInt32 frame = g_vk_draw_currentFrame;

    // 1. Wait for the previous frame in this slot to finish
    // note: a timeout setting of UINT64_MAX means that the function will wait
    // indefinitely
    vkWaitForFences(params->device, 1, &g_vk_draw_inFlightFences[frame],
                    VK_TRUE, UINT64_MAX);

    // 2. Acquire an image from the swap chain
    snVkSwapChainRecreateParams swapchainRecreateParams = {0};
    swapchainRecreateParams.device = params->device;
    swapchainRecreateParams.physicalDevice = params->physicalDevice;
    swapchainRecreateParams.ctx = params->ctx;
    swapchainRecreateParams.surface = params->surface;
    swapchainRecreateParams.graphicsQueueFamilyIndex =
        params->graphicsQueueFamilyIndex;
    swapchainRecreateParams.presentQueueFamilyIndex =
        params->presentQueueFamilyIndex;
    swapchainRecreateParams.renderPass = params->renderPass;

    snVkAcquireNextImageParams acquireNextImageParams = {0};
    acquireNextImageParams.device = params->device;
    acquireNextImageParams.swapchain = params->swapchain;
    acquireNextImageParams.signalSemaphore =
        g_vk_draw_imageAvailableSemaphores[frame];
    acquireNextImageParams.swapchainRecreateParams = &swapchainRecreateParams;

    snUInt32 imageIndex = 0;
    snError err = sn_vk_draw_acquireNextImageFromSwapChain(
        &acquireNextImageParams, &imageIndex);
    if (err != SN_OK) {
        // the last error is already set
        return err;
    }

    if (imageIndex >= SN_GL_MAX_SWAPCHAIN_IMAGES) {
        SN_RETURN_ERR(SN_ERR_VK_DRAW_FRAME,
                      "vk: draw: swapchain image index %u out of range",
                      imageIndex);
    }
    g_vk_draw_imageIndex = imageIndex;

    // 3. Begin recording the command buffer which draws onto that image
    // note: the in-flight fence is reset in sn_vk_draw_frameEnd, right
    // before the submit that signals it again, so a frame that fails before
    // submitting never leaves the fence unsignaled
    vkResetCommandBuffer(g_vk_draw_commandBuffers[frame], 0);
    err = sn_vk_draw_beginRecording(params, g_vk_draw_commandBuffers[frame]);
    if (err != SN_OK) {
        return err;
    }

    g_vk_draw_frameOpen = true;
    return SN_OK;
}

// ---------------------------------------------------------
snError sn_vk_draw_frameEnd(const snVkDrawFrameParams* params) {
    // sanity checks
    SN_ASSERT(g_vk_draw_init);
    SN_ASSERT(g_vk_draw_frameOpen);
    SN_ASSERT(params);
    SN_ASSERT(params->device != VK_NULL_HANDLE);
    SN_ASSERT(params->graphicsQueue != VK_NULL_HANDLE);
    SN_ASSERT(params->presentQueue != VK_NULL_HANDLE);
    SN_ASSERT(params->swapchain != VK_NULL_HANDLE);

    snUInt32 frame = g_vk_draw_currentFrame;
    VkCommandBuffer commandBuffer = g_vk_draw_commandBuffers[frame];

    // The frame is closed whatever happens below
    g_vk_draw_frameOpen = false;
    g_vk_draw_currentFrame = (frame + 1) % SN_GL_MAX_FRAMES_IN_FLIGHT;

    // 1. End the render pass and the command buffer
    vkCmdEndRenderPass(commandBuffer);
    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
        SN_RETURN_ERR(SN_ERR_VK_COMMAND_BUFFER_REC_END,
                      "vk: failed to record command buffer");
    }

    // 2. Submit the recorded command buffer
    // Reset the fence only now that work is about to be submitted
    vkResetFences(params->device, 1, &g_vk_draw_inFlightFences[frame]);

    snError err =
        sn_vk_draw_submitCommandBuffer(&(snVkSubmitCommandBufferParams){
            .graphicsQueue = params->graphicsQueue,
            .commandBuffer = commandBuffer,
            .waitSemaphore = g_vk_draw_imageAvailableSemaphores[frame],
            .signalSemaphore =
                g_vk_draw_renderFinishedSemaphores[g_vk_draw_imageIndex],
            .signalFence = g_vk_draw_inFlightFences[frame],
        });
    if (err != SN_OK) {
        return err;
    }

    // 3. Present the swap chain image
    return sn_vk_draw_presentSwapchainImage(&(snVkPresentImageParams){
        .presentQueue = params->presentQueue,
        .swapchain = params->swapchain,
        .imageIndex = g_vk_draw_imageIndex,
        .waitSemaphore =
            g_vk_draw_renderFinishedSemaphores[g_vk_draw_imageIndex],
    });
}

// ---------------------------------------------------------
snError sn_vk_draw_createCommandBuffers(VkDevice device,
                                        VkCommandPool commandPool) {
    SN_ASSERT(g_vk_draw_init);
    SN_ASSERT(commandPool != VK_NULL_HANDLE);
    SN_ASSERT(device != VK_NULL_HANDLE);

    // This structure is used to allocate command buffers
    // from the command pool set in g_vk_command_pool
    VkCommandBufferAllocateInfo allocInfo = {0};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = commandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = SN_GL_MAX_FRAMES_IN_FLIGHT;

    // The command buffers is allocated from the command pool
    if (vkAllocateCommandBuffers(device, &allocInfo,
                                 g_vk_draw_commandBuffers) != VK_SUCCESS) {
        SN_RETURN_ERR(SN_ERR_VK_COMMAND_BUFFER_CREATE,
                      "vk: failed to allocate command buffer");
    }

    SN_LOG_DEBUG("vk: command buffer allocated successfully");

    return SN_OK;
}

/**
 * @brief Callback function to handle window resize events.
 *
 * This function is called whenever the window is resized. It updates
 * the necessary components to accommodate the new window dimensions.
 *
 * @param width The new width of the window.
 * @param height The new height of the window.
 */
static void sn_vk_draw_windowResizeEventCallback(void) {
    SN_LOG_DEBUG("vk: draw: window resized");
    g_vk_draw_framebufferResized = true;
}

/**
 * @brief Callback function to handle window minimize events.
 *
 * This function is called when the window minimize event occurs.
 *
 * @param minimized A boolean value indicating whether the window is minimized.
 *                   - `true` if the window is minimized.
 *                   - `false` if the window is restored.
 */
static void sn_vk_draw_windowMinimizeEventCallback(snBool minimized) {
    if (minimized) {
        SN_LOG_DEBUG("vk: draw: window minimized");
    } else {
        SN_LOG_DEBUG("vk: draw: window restored");
    }
    g_vk_draw_windowMinimized = minimized;
}

// ---------------------------------------------------------
snError sn_vk_draw_init(void) {
    g_vk_draw_init = true;

    // Set up the window resize callback
    sn_pal_setWindowResizeEventCallback(sn_vk_draw_windowResizeEventCallback);

    // Set up the window minimize/restore callback
    sn_pal_setWindowMinimizeEventCallback(
        sn_vk_draw_windowMinimizeEventCallback);

    return SN_OK;
}

// ---------------------------------------------------------
void sn_vk_draw_shutDown(VkDevice device) {
    if (g_vk_draw_init && device != VK_NULL_HANDLE) {
        sn_vk_draw_destroySyncPrimitives(device);
    }
    g_vk_draw_currentFrame = 0;
    g_vk_draw_imageIndex = 0;
    g_vk_draw_frameOpen = false;
    g_vk_draw_init = false;
    SN_LOG_DEBUG("vk: drawing submodule shut down");
}

// ---------------------------------------------------------
snUInt32 sn_vk_draw_getCurrentFrame(void) { return g_vk_draw_currentFrame; }

// ---------------------------------------------------------
void sn_vk_draw_recordDraw(const snVkDrawCallParams* params) {
    // sanity checks
    SN_ASSERT(g_vk_draw_init);
    SN_ASSERT(g_vk_draw_frameOpen);
    SN_ASSERT(params);
    SN_ASSERT(params->layout != VK_NULL_HANDLE);
    SN_ASSERT(params->vertexBuffer != VK_NULL_HANDLE);
    SN_ASSERT(params->indexBuffer != VK_NULL_HANDLE);
    SN_ASSERT(params->indexCount > 0);
    SN_ASSERT(params->pushData != NULL);
    SN_ASSERT(params->pushSize > 0);

    VkCommandBuffer commandBuffer =
        g_vk_draw_commandBuffers[g_vk_draw_currentFrame];

    // Per-draw data (the model matrix) for the vertex shader, at offset 0
    vkCmdPushConstants(commandBuffer, params->layout,
                       VK_SHADER_STAGE_VERTEX_BIT, SN_VK_PUSH_MODEL_OFFSET,
                       params->pushSize, params->pushData);

    // One interleaved snGLVertex buffer at binding 0, 16-bit indices
    VkDeviceSize vertexOffset = 0;
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, &params->vertexBuffer,
                           &vertexOffset);
    vkCmdBindIndexBuffer(commandBuffer, params->indexBuffer, 0,
                         VK_INDEX_TYPE_UINT16);
    vkCmdDrawIndexed(commandBuffer, params->indexCount, 1, 0, 0, 0);
}

// ---------------------------------------------------------
void sn_vk_draw_pushConstants(VkPipelineLayout layout, snUInt32 offset,
                              snUInt32 size, const void* data) {
    // sanity checks
    SN_ASSERT(g_vk_draw_init);
    SN_ASSERT(g_vk_draw_frameOpen);
    SN_ASSERT(layout != VK_NULL_HANDLE);
    SN_ASSERT(size > 0);
    SN_ASSERT(data != NULL);

    // Push constants stay in the command buffer until overwritten, so this
    // applies to every later draw in the frame
    vkCmdPushConstants(g_vk_draw_commandBuffers[g_vk_draw_currentFrame], layout,
                       VK_SHADER_STAGE_VERTEX_BIT, offset, size, data);
}
