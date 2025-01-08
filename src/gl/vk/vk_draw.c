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
 * vk_draw.c
 * ---------------
 * Vulkan: Drawing functions
 */

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "aperture/log.h"
#include "aperture/limits.h"
#include "pal/pal_internal.h"
#include "gl/vk/vk_draw.h"
#include "gl/vk/vk_swapchain.h"
// clang-format on

// Drawing submodule initialization flag
static apBool g_vk_draw_init = false;

// Flag to indicate that the framebuffer has been resized
// This is used to recreate the swap chain when the window is resized
// see: ap_vk_draw_windowResizeCallback
// see: ap_vk_draw_acquireNextImageFromSwapChain
// see: ap_vk_draw_renderOneFrame
// see: ap_vk_init
static apBool g_vk_draw_framebufferResized = false;

/**
 * @brief A global boolean variable indicating whether the Vulkan draw window is
 * minimized.
 *
 * This variable is used to track the minimized state of the Vulkan draw window.
 * It is initialized to false, meaning the window is not minimized by default.
 */
static apBool g_vk_draw_windowMinimized = false;

// Drawing synchronization primitives
// -------------------------------
// We'll need one semaphore to signal that an image has been acquired from
// the swapchain and is ready for rendering, another one to signal that
// rendering has finished and presentation can happen, and a fence to make
// sure only one frame is rendering at a time.

// these semaphores is signaled when an image has been acquired from the
// swapchain
static VkSemaphore
    g_vk_draw_imageAvailableSemaphores[AP_GL_MAX_FRAMES_IN_FLIGHT] = {
        VK_NULL_HANDLE, VK_NULL_HANDLE};

// these semaphores is signaled when rendering has finished and presentation can
// happen
static VkSemaphore
    g_vk_draw_renderFinishedSemaphores[AP_GL_MAX_FRAMES_IN_FLIGHT] = {
        VK_NULL_HANDLE, VK_NULL_HANDLE};

// these fences is used to make sure only one frame is rendering at a time
static VkFence g_vk_draw_inFlightFences[AP_GL_MAX_FRAMES_IN_FLIGHT] = {
    VK_NULL_HANDLE, VK_NULL_HANDLE};

// Command buffer used for drawing
// NOTE: I'm not entirely sure if this is going to be the
// way rendering is going to be in this engine, we'll see about it
static VkCommandBuffer g_vk_draw_commandBuffers[AP_GL_MAX_FRAMES_IN_FLIGHT] = {
    VK_NULL_HANDLE, VK_NULL_HANDLE};
/**
 * @brief Creates synchronization primitives for Vulkan drawing operations.
 *
 * This function creates semaphores and a fence to synchronize rendering and
 * presentation in a Vulkan application. It ensures that only one frame is
 * rendered at a time and that rendering and presentation operations are
 * properly synchronized.
 *
 * @return apError Returns AP_OK on success, or an appropriate error code on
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
apError ap_vk_draw_createSyncPrimitives(VkDevice device) {
    AP_ASSERT(g_vk_draw_init);
    AP_ASSERT(device != VK_NULL_HANDLE);

    // Create semaphores for drawing synchronization
    // see:
    // https://vulkan-tutorial.com/Drawing_a_triangle/Drawing/Rendering_and_presentation
    // see: ap_vk_draw_renderOneFrame

    // Create semaphores for drawing synchronization
    // These are used to synchronize rendering and presentation
    VkSemaphoreCreateInfo semaphoreInfo = {0};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    for (apUInt32 i = 0; i < AP_GL_MAX_FRAMES_IN_FLIGHT; ++i) {
        if (vkCreateSemaphore(device, &semaphoreInfo, NULL,
                              &g_vk_draw_imageAvailableSemaphores[i]) !=
                VK_SUCCESS ||
            vkCreateSemaphore(device, &semaphoreInfo, NULL,
                              &g_vk_draw_renderFinishedSemaphores[i]) !=
                VK_SUCCESS) {
            AP_RETURN_ERR(AP_ERR_VK_SYNC_PRIMITIVES_CREATE,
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

    for (apUInt32 i = 0; i < AP_GL_MAX_FRAMES_IN_FLIGHT; i++) {
        if (vkCreateFence(device, &fenceInfo, NULL,
                          &g_vk_draw_inFlightFences[i]) != VK_SUCCESS) {
            AP_RETURN_ERR(AP_ERR_VK_SYNC_PRIMITIVES_CREATE,
                          "vk: error creating fences");
        }
    }

    AP_LOG_DEBUG("vk: draw synchronization primitives created successfully");
    return AP_OK;
}

/**
 * @brief Destroys Vulkan draw synchronization primitives.
 *
 * This function destroys the semaphores and fence used for synchronizing
 * image availability and rendering completion in Vulkan. It ensures that
 * the Vulkan instance and logical device are valid before proceeding with
 * the destruction of these synchronization primitives.
 */
static void ap_vk_draw_destroySyncPrimitives(VkDevice device) {
    if (device) {
        for (apUInt32 i = 0; i < AP_GL_MAX_FRAMES_IN_FLIGHT; i++) {
            // Destroy semaphores
            if (g_vk_draw_imageAvailableSemaphores[i] != VK_NULL_HANDLE) {
                vkDestroySemaphore(device,
                                   g_vk_draw_imageAvailableSemaphores[i], NULL);
            }
            if (g_vk_draw_renderFinishedSemaphores[i] != VK_NULL_HANDLE) {
                vkDestroySemaphore(device,
                                   g_vk_draw_renderFinishedSemaphores[i], NULL);
            }

            // Destroy fences
            if (g_vk_draw_inFlightFences[i] != VK_NULL_HANDLE) {
                vkDestroyFence(device, g_vk_draw_inFlightFences[i], NULL);
            }
        }
    }

    AP_LOG_DEBUG("vk: draw synchronization primitives destroyed successfully");
}

/**
 * @brief Parameters for submitting a command buffer to a Vulkan queue.
 */
typedef struct apVkSubmitCommandBufferParams {
    VkQueue graphicsQueue;         /**< The graphics queue. */
    VkCommandBuffer commandBuffer; /**< The command buffer to submit. */
    VkSemaphore waitSemaphore; /**< Semaphore to wait on before queue submission
                                  batch execution. */
    VkSemaphore signalSemaphore; /**< Semaphore to signal per each queue
                                    submission batch after execution. */
    VkFence signalFence; /**< Fence to signal when all submitted command buffers
                            have completed execution. */
} apVkSubmitCommandBufferParams;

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
 * @return Returns AP_OK on successful submission, or an error code if the
 *         submission fails.
 */
static apError ap_vk_draw_submitCommandBuffer(
    apVkSubmitCommandBufferParams* params) {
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
        AP_RETURN_ERR(AP_ERR_VK_DRAW_FRAME,
                      "vk: failed to submit draw command buffer");
    }

    return AP_OK;
}

/**
 * @brief Parameters for presenting an image using Vulkan.
 *
 * This structure contains the necessary parameters to present an image
 * using Vulkan's presentation mechanism.
 */
typedef struct apVkPresentImageParams {
    VkQueue presentQueue;      /**< The present queue */
    VkSwapchainKHR swapchain;  /**< The swapchain */
    uint32_t imageIndex;       /**< The index of the image to present */
    VkSemaphore waitSemaphore; /**< Semaphore to wait on before presentation can
                                  happen */
} apVkPresentImageParams;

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
 * @return Returns AP_OK on success, or an appropriate error code on failure.
 */
static apError ap_vk_draw_presentSwapchainImage(
    apVkPresentImageParams* params) {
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
    if (vkQueuePresentKHR(params->presentQueue, &presentInfo) != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_DRAW_FRAME, "vk: failed to present swap chain");
    }
    return AP_OK;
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
typedef struct apVkAcquireNextImageParams {
    VkDevice device;
    VkSwapchainKHR swapchain;
    VkSemaphore signalSemaphore;
    apVkSwapChainRecreateParams* swapchainRecreateParams;
} apVkAcquireNextImageParams;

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
 * @return Returns `AP_OK` on success, or an appropriate error code on failure.
 */
static apError ap_vk_draw_acquireNextImageFromSwapChain(
    apVkAcquireNextImageParams* params, apUInt32* imageIndex) {
    VkResult result = vkAcquireNextImageKHR(params->device, params->swapchain,
                                            UINT64_MAX, params->signalSemaphore,
                                            VK_NULL_HANDLE, imageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR ||
        g_vk_draw_framebufferResized) {
        // The swap chain has become incompatible with the surface and can no
        // longer be used for rendering. Usually happens after a window resize.

        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            AP_LOG_WARN("vk: swap chain out of date (%s), recreating...",
                        string_VkResult(result));
        } else if (result == VK_SUBOPTIMAL_KHR) {
            AP_LOG_WARN("vk: swap chain suboptimal (%s), recreating...",
                        string_VkResult(result));
        } else {
            AP_LOG_WARN("vk: window resized, recreating swap chain...");
        }

        // Reset the flag
        g_vk_draw_framebufferResized = false;

        // Recreate the swap chain
        apError err =
            ap_vk_swap_recreateSwapChain(params->swapchainRecreateParams);
        if (err != AP_OK) {
            AP_RETURN_ERR(AP_ERR_VK_DRAW_FRAME,
                          "vk: draw: failed to recreate swap chain");
        }

        // inform that the swap chain has been recreated
        AP_RETURN_ERR(AP_ERR_VK_DRAW_SWAPCHAIN_RECREATED,
                      "vk: draw: swap chain recreated");
    }

    if (result != VK_SUCCESS) {
        // Something went wrong
        AP_RETURN_ERR(AP_ERR_VK_DRAW_FRAME,
                      "vk: draw: failed to acquire next image from swap chain");
    }

    return AP_OK;
}

// ---------------------------------------------------------
void ap_vk_draw_renderOneFrame(apVkDrawFrameParams* params) {
    // sanity checks
    AP_ASSERT(g_vk_draw_init);
    AP_ASSERT(g_vk_draw_imageAvailableSemaphores != VK_NULL_HANDLE);
    AP_ASSERT(g_vk_draw_renderFinishedSemaphores != VK_NULL_HANDLE);
    AP_ASSERT(g_vk_draw_inFlightFences != VK_NULL_HANDLE);
    AP_ASSERT(g_vk_draw_commandBuffers != VK_NULL_HANDLE);
    AP_ASSERT(params);
    AP_ASSERT(params->device != VK_NULL_HANDLE);
    AP_ASSERT(params->physicalDevice != VK_NULL_HANDLE);
    AP_ASSERT(params->swapchain != VK_NULL_HANDLE);
    AP_ASSERT(params->graphicsQueue != VK_NULL_HANDLE);
    AP_ASSERT(params->presentQueue != VK_NULL_HANDLE);
    AP_ASSERT(params->graphicsPipeline != VK_NULL_HANDLE);
    AP_ASSERT(params->renderPass != VK_NULL_HANDLE);
    AP_ASSERT(params->swapchainExtent.width > 0);
    AP_ASSERT(params->swapchainExtent.height > 0);
    AP_ASSERT(params->swapchainFramebuffers != NULL);
    AP_ASSERT(params->swapchain != VK_NULL_HANDLE);
    AP_ASSERT(params->surface != VK_NULL_HANDLE);
    AP_ASSERT(params->ctx != NULL);

    // don't bother rendering if the window is minimized
    if (g_vk_draw_windowMinimized) {
        return;
    }

    // current frame
    static apUInt32 currentFrame = 0;

    // latest error
    apError err = AP_OK;

    // 1. Wait for the previous frame to finish
    // --------------------------

    // Wait for the previous frame to finish
    // note: a timeout setting of UINT64_MAX means that the function will wait
    // indefinitely
    vkWaitForFences(params->device, 1, &g_vk_draw_inFlightFences[currentFrame],
                    VK_TRUE, UINT64_MAX);

    // 3. Acquire an image from the swap chain
    // --------------------------
    apUInt32 imageIndex;

    apVkSwapChainRecreateParams swapchainRecreateParams = {0};
    swapchainRecreateParams.device = params->device;
    swapchainRecreateParams.physicalDevice = params->physicalDevice;
    swapchainRecreateParams.ctx = params->ctx;
    swapchainRecreateParams.surface = params->surface;
    swapchainRecreateParams.graphicsQueueFamilyIndex =
        params->graphicsQueueFamilyIndex;
    swapchainRecreateParams.presentQueueFamilyIndex =
        params->presentQueueFamilyIndex;
    swapchainRecreateParams.renderPass = params->renderPass;

    apVkAcquireNextImageParams acquireNextImageParams = {0};
    acquireNextImageParams.device = params->device;
    acquireNextImageParams.swapchain = params->swapchain;
    acquireNextImageParams.signalSemaphore =
        g_vk_draw_imageAvailableSemaphores[currentFrame];
    acquireNextImageParams.swapchainRecreateParams = &swapchainRecreateParams;

    err = ap_vk_draw_acquireNextImageFromSwapChain(&acquireNextImageParams,
                                                   &imageIndex);
    if (err != AP_OK) {
        AP_LOG_ERROR("%s", ap_err_getLastError());
        return;
    }

    // Reset the fence after waiting
    // Only reset the fence if we are submitting work
    vkResetFences(params->device, 1, &g_vk_draw_inFlightFences[currentFrame]);

    // 4. Record a command buffer which draws the scene onto that image
    // --------------------------

    // reset the command buffer
    vkResetCommandBuffer(g_vk_draw_commandBuffers[currentFrame], 0);

    // Record the command buffer
    err = ap_vk_draw_recordCommandBuffer(&(apVkRecordCommandBufferParams){
        .imageIndex = imageIndex,
        .renderPass = params->renderPass,
        .swapChainExtent = params->swapchainExtent,
        .swapChainFramebuffers = params->swapchainFramebuffers,
        .graphicsPipeline = params->graphicsPipeline,
        .commandBuffer = g_vk_draw_commandBuffers[currentFrame],
    });
    if (err != AP_OK) {
        AP_LOG_ERROR("vk: failed to record command buffer");
        return;
    }

    // 3. Submit the recorded command buffer
    // --------------------------
    if (ap_vk_draw_submitCommandBuffer(&(apVkSubmitCommandBufferParams){
            .graphicsQueue = params->graphicsQueue,
            .commandBuffer = g_vk_draw_commandBuffers[currentFrame],
            .waitSemaphore = g_vk_draw_imageAvailableSemaphores[currentFrame],
            .signalSemaphore = g_vk_draw_renderFinishedSemaphores[currentFrame],
            .signalFence = g_vk_draw_inFlightFences[currentFrame],
        }) != AP_OK) {
        AP_LOG_ERROR("%s", ap_err_getLastError());
        return;
    }

    // 3. Present the swap chain image
    // --------------------------
    if (ap_vk_draw_presentSwapchainImage(&(apVkPresentImageParams){
            .presentQueue = params->presentQueue,
            .swapchain = params->swapchain,
            .imageIndex = imageIndex,
            .waitSemaphore = g_vk_draw_renderFinishedSemaphores[currentFrame],
        }) != AP_OK) {
        AP_LOG_ERROR("%s", ap_err_getLastError());
        return;
    }

    // Move to the next frame
    currentFrame = (currentFrame + 1) % AP_GL_MAX_FRAMES_IN_FLIGHT;
}

// ---------------------------------------------------------
apError ap_vk_draw_createCommandBuffers(VkDevice device,
                                        VkCommandPool commandPool) {
    AP_ASSERT(g_vk_draw_init);
    AP_ASSERT(commandPool != VK_NULL_HANDLE);
    AP_ASSERT(device != VK_NULL_HANDLE);

    // This structure is used to allocate command buffers
    // from the command pool set in g_vk_command_pool
    VkCommandBufferAllocateInfo allocInfo = {0};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = commandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = AP_GL_MAX_FRAMES_IN_FLIGHT;

    // The command buffers is allocated from the command pool
    if (vkAllocateCommandBuffers(device, &allocInfo,
                                 g_vk_draw_commandBuffers) != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_COMMAND_BUFFER_CREATE,
                      "vk: failed to allocate command buffer");
    }

    AP_LOG_DEBUG("vk: command buffer allocated successfully");

    return AP_OK;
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
static void ap_vk_draw_windowResizeEventCallback(void) {
    AP_LOG_DEBUG("vk: draw: window resized");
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
static void ap_vk_draw_windowMinimizeEventCallback(apBool minimized) {
    if (minimized) {
        AP_LOG_DEBUG("vk: draw: window minimized");
    } else {
        AP_LOG_DEBUG("vk: draw: window restored");
    }
    g_vk_draw_windowMinimized = minimized;
}

// ---------------------------------------------------------
apError ap_vk_draw_init(void) {
    g_vk_draw_init = true;

    // Set up the window resize callback
    ap_pal_setWindowResizeEventCallback(ap_vk_draw_windowResizeEventCallback);

    // Set up the window minimize/restore callback
    ap_pal_setWindowMinimizeEventCallback(
        ap_vk_draw_windowMinimizeEventCallback);

    return AP_OK;
}

// ---------------------------------------------------------
void ap_vk_draw_shutDown(VkDevice device) {
    if (g_vk_draw_init && device != VK_NULL_HANDLE) {
        ap_vk_draw_destroySyncPrimitives(device);
    }
    g_vk_draw_init = false;
    AP_LOG_DEBUG("vk: drawing submodule shut down");
}

// ---------------------------------------------------------
apError ap_vk_draw_recordCommandBuffer(apVkRecordCommandBufferParams* params) {
    // sanity checks
    AP_ASSERT(g_vk_draw_init);
    AP_ASSERT(params);
    AP_ASSERT(params->renderPass != VK_NULL_HANDLE);
    AP_ASSERT(params->swapChainExtent.width > 0);
    AP_ASSERT(params->swapChainExtent.height > 0);
    AP_ASSERT(params->swapChainFramebuffers != NULL);
    AP_ASSERT(params->graphicsPipeline != VK_NULL_HANDLE);
    AP_ASSERT(params->commandBuffer != VK_NULL_HANDLE);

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

    if (vkBeginCommandBuffer(params->commandBuffer, &beginInfo) != VK_SUCCESS) {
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

    vkCmdBeginRenderPass(params->commandBuffer, &renderPassInfo,
                         VK_SUBPASS_CONTENTS_INLINE);

    // Bind the graphics pipeline
    vkCmdBindPipeline(params->commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
                      params->graphicsPipeline);

    // Set the viewport
    VkViewport viewport = {0};
    viewport.x = 0.0F;
    viewport.y = 0.0F;
    viewport.width = (float)(params->swapChainExtent.width);
    viewport.height = (float)(params->swapChainExtent.height);
    viewport.minDepth = 0.0F;
    viewport.maxDepth = 1.0F;
    vkCmdSetViewport(params->commandBuffer, 0, 1, &viewport);

    // Set the scissor
    VkRect2D scissor = {0};
    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent = params->swapChainExtent;
    vkCmdSetScissor(params->commandBuffer, 0, 1, &scissor);

    // Actually, draw!
    vkCmdDraw(params->commandBuffer, 3, 1, 0, 0);

    // End the render pass
    vkCmdEndRenderPass(params->commandBuffer);

    // -- End recording the command buffer
    if (vkEndCommandBuffer(params->commandBuffer) != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_COMMAND_BUFFER_REC_END,
                      "vk: failed to record command buffer");
    }

    return AP_OK;
}
