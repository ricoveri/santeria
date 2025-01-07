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
 * vk_swapchain.c
 * ---------------
 * Vulkan: Core functions
 */

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "aperture/memory/memory.h"
#include "aperture/log.h"
#include "aperture/math/math_numbers.h"
#include "aperture/pal/pal_gfx.h"
#include "gl/vk/vk_swapchain.h"
// clang-format on

// Swap chain preferred format and color space
#define AP_VK_SWAPCHAIN_SURF_FORMAT VK_FORMAT_B8G8R8A8_SRGB
#define AP_VK_SWAPCHAIN_SURF_COLOR_SPACE VK_COLOR_SPACE_SRGB_NONLINEAR_KHR

// According to Vulkan tutorial:
// ------------------------------
// In VK_PRESENT_MODE_MAILBOX_KHR, instead of blocking the application when the
// queue is full, the images that are already queued are simply replaced with
// the newer ones. This mode can be used to render frames as fast as possible
// while still avoiding tearing, resulting in fewer latency issues than standard
// vertical sync. If it's like this, that makes it the best present mode for
// games and other applications where low latency is important.
#define AP_VK_SWAPCHAIN_PRESENT_MODE VK_PRESENT_MODE_MAILBOX_KHR

// Memory allocator
static apMemoryAllocator* g_vk_swap_allocator = NULL;

// submodule initialization flag
static apBool g_vk_swap_init = false;

/**
 * @brief Structure to hold Vulkan swap chain information.
 *
 * This structure contains the Vulkan swap chain handle, the images associated
 * with the swap chain, the image format, and the extent (resolution in pixels).
 */
static struct {
    VkSwapchainKHR swapChain;  // the swap chain
    VkImage* images;           // the swap chain images
    VkImageView* imageViews;   // the image views
    VkFormat imageFormat;      // the image format
    apUInt32 imageCount;       // the number of images in the swap chain
    VkExtent2D extent;  // the extent (resolution in pixels, width and height)
    VkFramebuffer* framebuffers;  // the framebuffers
} g_vk_swapChainInfo = {0};

// ---------------------------------------------------------
void ap_vk_swap_destroySwapChainSupportDetails(
    apVkSwapChainSupportDetails* details) {
    AP_MEM_FREE(g_vk_swap_allocator, details->formats);
    AP_MEM_FREE(g_vk_swap_allocator, details->presentModes);
    AP_MEM_FREE(g_vk_swap_allocator, details);
}

// ---------------------------------------------------------
apError ap_vk_swap_querySwapChainSupport(apVkSwapChainSupportDetails** details,
                                         VkPhysicalDevice device,
                                         VkSurfaceKHR surface) {
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swap_allocator);

    // get the surface capabilities
    // ----------------------------
    apError err = ap_mem_malloc(g_vk_swap_allocator, (void**)details,

                                sizeof(apVkSwapChainSupportDetails));
    if (err != AP_OK) {
        return err;
    }
    AP_MEM_ZERO(*details, sizeof(apVkSwapChainSupportDetails));
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface,
                                              &(*details)->capabilities);

    // get the surface formats
    // ----------------------------

    // 1. get the number of surface formats
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface,
                                         &(*details)->formatCount, NULL);

    // 2. get the surface formats
    if ((*details)->formatCount != 0) {
        apError err =
            ap_mem_malloc(g_vk_swap_allocator, (void**)&(*details)->formats,
                          (*details)->formatCount * sizeof(VkSurfaceFormatKHR));
        if (err != AP_OK) {
            ap_vk_swap_destroySwapChainSupportDetails(*details);
            return err;
        }
        vkGetPhysicalDeviceSurfaceFormatsKHR(
            device, surface, &(*details)->formatCount, (*details)->formats);
    }

    // get the presentation modes
    // ----------------------------

    // 2. get the number of presentation modes
    vkGetPhysicalDeviceSurfacePresentModesKHR(
        device, surface, &(*details)->presentModeCount, NULL);

    // 2. get the presentation modes
    if ((*details)->presentModeCount != 0) {
        // details.presentModes.resize(presentModeCount);
        apError err = ap_mem_malloc(
            g_vk_swap_allocator, (void**)&(*details)->presentModes,
            (*details)->presentModeCount * sizeof(VkPresentModeKHR));
        if (err != AP_OK) {
            ap_vk_swap_destroySwapChainSupportDetails(*details);
            return err;
        }
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface,
                                                  &(*details)->presentModeCount,
                                                  (*details)->presentModes);
    }

    return AP_OK;
}

/**
 * @brief Chooses the best available swap surface format.
 *
 * This function iterates through the list of available surface formats and
 * selects the one that best suits the requirements. The preferred format is
 * a 32-bit BGRA color format with sRGB color space. If such a format is not
 * found, the function returns the first available format.
 *
 * @param availableFormats Pointer to an array of available VkSurfaceFormatKHR
 * structures.
 * @param formatCount The number of available formats in the array.
 * @return The chosen VkSurfaceFormatKHR structure.
 */
static VkSurfaceFormatKHR ap_vk_swap_chooseSwapSurfaceFormat(
    const VkSurfaceFormatKHR* availableFormats, const apUInt32 formatCount) {
    // go through the available formats and choose the one that suits us best
    // we prefer a format that has a 32-bit BGRA color format with sRGB
    // otherwise, we just choose the first one if we can't find a suitable one
    for (apUInt32 i = 0; i < formatCount; i++) {
        if (availableFormats[i].format == AP_VK_SWAPCHAIN_SURF_FORMAT &&
            availableFormats[i].colorSpace ==
                AP_VK_SWAPCHAIN_SURF_COLOR_SPACE) {
            return availableFormats[i];
        }
    }

    return availableFormats[0];
}

// ---------------------------------------------------------
VkExtent2D ap_vk_swap_getExtent(void) {
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swap_allocator);
    return g_vk_swapChainInfo.extent;
}

// ---------------------------------------------------------
VkFormat ap_vk_swap_getImageFormat(void) {
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swap_allocator);
    AP_ASSERT(g_vk_swapChainInfo.imageFormat);
    return g_vk_swapChainInfo.imageFormat;
}

/**
 * @brief Chooses the swapchain present mode from the available modes.
 *
 * This function iterates through the list of available present modes and
 * selects the preferred present mode defined by AP_VK_SWAPCHAIN_PRESENT_MODE.
 * If the preferred mode is not found, it defaults to VK_PRESENT_MODE_FIFO_KHR.
 *
 * @param availableModes A pointer to an array of available VkPresentModeKHR
 * modes.
 * @param modeCount The number of available present modes.
 * @return The chosen VkPresentModeKHR.
 */
static VkPresentModeKHR ap_vk_swap_chooseSwapPresentMode(
    const VkPresentModeKHR* availableModes, const apUInt32 modeCount) {
    for (apUInt32 i = 0; i < modeCount; i++) {
        if (availableModes[i] == AP_VK_SWAPCHAIN_PRESENT_MODE) {
            return availableModes[i];
        }
    }
    AP_LOG_WARN(
        "vk: preferred swapchain present mode not found, using "
        "VK_PRESENT_MODE_FIFO_KHR");
    return VK_PRESENT_MODE_FIFO_KHR;
}

/**
 * @brief Chooses the swap extent for the Vulkan swapchain.
 *
 * This function determines the appropriate swap extent (width and height) for
 * the Vulkan swapchain based on the provided surface capabilities and the
 * current context size.
 *
 * @param ctx Pointer to the graphics context.
 * @param capabilities Pointer to the Vulkan surface capabilities structure.
 * @param extent Pointer to the VkExtent2D structure where the chosen extent
 * will be stored.
 * @return apError Returns AP_OK on success, or an appropriate error code on
 * failure.
 *
 * The function first checks if the current extent is already set (i.e., not
 * equal to UINT32_MAX). If it is set, it directly assigns the current extent to
 * the provided extent pointer. Otherwise, it retrieves the size of the context
 * (in pixels) and clamps the width and height to the minimum and maximum
 * extents specified in the surface capabilities.
 */
static apError ap_vk_swap_chooseSwapExtent(
    apGfxCtx* ctx, const VkSurfaceCapabilitiesKHR* capabilities,
    VkExtent2D* extent) {
    if (capabilities->currentExtent.width !=
        UINT32_MAX) {  // if the current extent is already set
        *extent = capabilities->currentExtent;
    } else {
        apInt32 width;
        apInt32 height;

        // get the size of the context (in pixels)
        apError err = ap_pal_gfxGetCtxSize(ctx, &width, &height);
        if (err != AP_OK) {
            return err;
        }

        VkExtent2D actualExtent = {(apUInt32)(width), (apUInt32)(height)};

        // clamp the width and height to the min and max extents
        actualExtent.width = AP_MATH_CLAMP(actualExtent.width,
                                           capabilities->minImageExtent.width,
                                           capabilities->maxImageExtent.width);

        actualExtent.height = AP_MATH_CLAMP(
            actualExtent.height, capabilities->minImageExtent.height,
            capabilities->maxImageExtent.height);

        *extent = actualExtent;
    }

    return AP_OK;
}

// FIXME: doc me
static apError ap_vk_swap_cleanupSwapChain(VkDevice logicalDevice) {
    AP_LOG_DEBUG("vk: cleaning up swap chain");
    // Free framebuffers
    // -----------------
    if (g_vk_swapChainInfo.framebuffers) {
        for (apUInt32 i = 0; i < g_vk_swapChainInfo.imageCount; i++) {
            vkDestroyFramebuffer(logicalDevice,
                                 g_vk_swapChainInfo.framebuffers[i], NULL);
        }
        AP_MEM_FREE(g_vk_swap_allocator, g_vk_swapChainInfo.framebuffers);
    }
    AP_LOG_DEBUG("vk: framebuffers destroyed successfully");

    // Cleanup Vulkan swap chain
    // -------------------------
    if (g_vk_swapChainInfo.swapChain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(logicalDevice, g_vk_swapChainInfo.swapChain,
                              NULL);
        g_vk_swapChainInfo.swapChain = VK_NULL_HANDLE;
    }
    AP_LOG_DEBUG("vk: swap chain destroyed successfully");

    // Free image views
    // ----------------
    for (apUInt32 i = 0; i < g_vk_swapChainInfo.imageCount; i++) {
        vkDestroyImageView(logicalDevice, g_vk_swapChainInfo.imageViews[i],
                           NULL);
    }
    AP_LOG_DEBUG("vk: image views destroyed successfully");

    // Free swap chain image views
    // ---------------------------
    AP_MEM_FREE(g_vk_swap_allocator, g_vk_swapChainInfo.imageViews);

    // Free swap chain images
    // ----------------------
    AP_MEM_FREE(g_vk_swap_allocator, g_vk_swapChainInfo.images);

    // Reset swap chain info
    // ---------------------------
    AP_MEM_ZERO(&g_vk_swapChainInfo, sizeof(g_vk_swapChainInfo));

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_swap_recreateSwapChain(apVkSwapChainRecreateParams* params) {
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swap_allocator);
    AP_ASSERT(params->device != VK_NULL_HANDLE);
    AP_ASSERT(params->physicalDevice != VK_NULL_HANDLE);
    AP_ASSERT(params->ctx);
    AP_ASSERT(params->surface != VK_NULL_HANDLE);
    AP_ASSERT(params->renderPass != VK_NULL_HANDLE);
    AP_ASSERT(g_vk_swapChainInfo.swapChain != VK_NULL_HANDLE);

    AP_LOG_DEBUG("vk: recreating swap chain");

    // FIXME: doc me
    vkDeviceWaitIdle(params->device);

    apError err = AP_OK;

    // cleanup the swap chain
    // ----------------------
    ap_vk_swap_cleanupSwapChain(params->device);

    // recreate swap chain
    // -------------------
    err = ap_vk_swap_createSwapChain(&(apVkCreateSwapChainParams){
        .ctx = params->ctx,
        .physicalDevice = params->physicalDevice,
        .logicalDevice = params->device,
        .surface = params->surface,
        .graphicsQueueFamilyIndex = params->graphicsQueueFamilyIndex,
        .presentQueueFamilyIndex = params->presentQueueFamilyIndex,
    });
    if (err != AP_OK) {
        return err;
    }

    AP_LOG_DEBUG("vk: swap chain recreated successfully");

    // recreate image views
    // --------------------
    err = ap_vk_swap_createImageViews(params->device);
    if (err != AP_OK) {
        return err;
    }

    AP_LOG_DEBUG("vk: image views recreated successfully");

    // recreate framebuffers
    // ---------------------
    err =
        ap_vk_swap_createFramebuffers(&(apVkSwapChainCreateFramebuffersParams){
            .device = params->device,
            .renderPass = params->renderPass,
        });
    if (err != AP_OK) {
        return err;
    }

    AP_LOG_DEBUG("vk: framebuffers recreated successfully");

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_swap_createSwapChain(apVkCreateSwapChainParams* params) {
    // sanity checks
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swap_allocator);
    AP_ASSERT(params->ctx);
    AP_ASSERT(params->physicalDevice);
    AP_ASSERT(params->surface);

    // query the swapchain support details
    apVkSwapChainSupportDetails* details = NULL;
    apError err = ap_vk_swap_querySwapChainSupport(
        &details, params->physicalDevice, params->surface);
    if (err != AP_OK) {
        return err;
    }

    // get the preferred surface format, present mode and extent
    // ---------------------------------------------------------

    // surface format
    VkSurfaceFormatKHR surfaceFormat = ap_vk_swap_chooseSwapSurfaceFormat(
        details->formats, details->formatCount);
    AP_LOG_DEBUG("vk: swap chain image format: %s",
                 string_VkFormat(surfaceFormat.format));
    AP_LOG_DEBUG("vk: swap chain color space: %s",
                 string_VkColorSpaceKHR(surfaceFormat.colorSpace));

    // present mode
    VkPresentModeKHR presentMode = ap_vk_swap_chooseSwapPresentMode(
        details->presentModes, details->presentModeCount);
    AP_LOG_DEBUG("vk: swap chain present mode: %s",
                 string_VkPresentModeKHR(presentMode));

    // extent (resolution)
    VkExtent2D extent;
    err = ap_vk_swap_chooseSwapExtent(params->ctx, &details->capabilities,
                                      &extent);
    AP_LOG_DEBUG("vk: swap chain extent: %ux%u", extent.width, extent.height);

    // get the number of images in the swap chain
    // ------------------------------------------
    apUInt32 imageCount = details->capabilities.minImageCount + 1;

    // We should also make sure to not exceed the maximum number of images while
    // doing this, where 0 is a special value that means that there is no
    // maximum:
    if (details->capabilities.maxImageCount > 0 &&
        imageCount > details->capabilities.maxImageCount) {
        imageCount = details->capabilities.maxImageCount;
    }

    // actually creating the swap chain
    // --------------------------------
    VkSwapchainCreateInfoKHR createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface =
        params->surface;  // the surface to create the swap chain
    createInfo.minImageCount =
        imageCount;  // the number of images in the swap chain
    createInfo.imageFormat = surfaceFormat.format;          // the image format
    createInfo.imageColorSpace = surfaceFormat.colorSpace;  // the color space
    createInfo.imageExtent = extent;  // the resolution of the swap chain images
    createInfo.imageArrayLayers = 1;

    // NOTE: consider changing me to VK_IMAGE_USAGE_TRANSFER_DST_BIT when
    // the time comes.
    // According to Vulkan tutorial:
    // -----------------------------
    // It is also possible that you'll render images to a separate image first
    // to perform operations like post-processing. In that case you may use a
    // value like VK_IMAGE_USAGE_TRANSFER_DST_BIT instead and use a memory
    // operation to transfer the rendered image to a swap chain image.
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;

    // Handle swap chain images used across multiple queue families
    // ------------------------------------------------------------
    // VK_SHARING_MODE_EXCLUSIVE: Best performance, explicit ownership transfer
    // VK_SHARING_MODE_CONCURRENT: No ownership transfer needed
    // The latter is used when the queue families are different
    apUInt32 queueFamilyIndices[] = {params->graphicsQueueFamilyIndex,
                                     params->presentQueueFamilyIndex};
    if (params->graphicsQueueFamilyIndex != params->presentQueueFamilyIndex) {
        createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices = queueFamilyIndices;
    } else {
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        createInfo.queueFamilyIndexCount = 0;   // Optional
        createInfo.pQueueFamilyIndices = NULL;  // Optional
    }
    AP_LOG_DEBUG("vk: swap chain image sharing mode: %s",
                 string_VkSharingMode(createInfo.imageSharingMode));

    // Handle the transformation of the images in the swap chain
    // we don't want any transformation to be applied to the images
    createInfo.preTransform = details->capabilities.currentTransform;

    // The compositeAlpha field specifies if the alpha channel should be used
    // for blending with other windows in the window system
    // tl;dr we don't want any blending with other windows
    // so we use VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;

    // The presentMode field specifies the presentation mode
    createInfo.presentMode = presentMode;
    createInfo.clipped =
        VK_TRUE;  // we don't care about the color of obscured pixels (e.g.
    // other windows in front of our window)

    // FIXME: we'll come back to this later
    // at the moment, we'll just set this to VK_NULL_HANDLE
    // since this involves creating a new swap chain from an existing one
    // e.g. when the window is resized etc.
    createInfo.oldSwapchain = VK_NULL_HANDLE;

    // actually, create the swap chain
    // -------------------------------
    if (vkCreateSwapchainKHR(params->logicalDevice, &createInfo, NULL,
                             &g_vk_swapChainInfo.swapChain) != VK_SUCCESS) {
        AP_LOG_ERROR("vk: failed to create swap chain");
        ap_vk_swap_destroySwapChainSupportDetails(details);
        AP_RETURN_ERR(AP_ERR_VK_SWAPCHAIN_CREATE,
                      "vk: failed to create swap chain");
    }

    // free the swapchain support details
    ap_vk_swap_destroySwapChainSupportDetails(details);

    // Retrieving the swap chain images
    // --------------------------------
    // In this step, we retrieve the swap chain images and store them in the
    // g_vk_swapChainInfo.images array.
    // These images will be used to render stuff :).

    // 1. get the number of images in the swap chain
    vkGetSwapchainImagesKHR(params->logicalDevice, g_vk_swapChainInfo.swapChain,
                            &imageCount, NULL);

    // 2. Allocate memory for the images
    err = ap_mem_malloc(g_vk_swap_allocator, (void**)&g_vk_swapChainInfo.images,
                        imageCount * sizeof(VkImage));
    if (err != AP_OK) {
        return err;
    }

    // 3. Get the images
    vkGetSwapchainImagesKHR(params->logicalDevice, g_vk_swapChainInfo.swapChain,
                            &imageCount, g_vk_swapChainInfo.images);

    // store the image format and extent in the swap chain info
    // we'll use them
    g_vk_swapChainInfo.imageFormat = surfaceFormat.format;
    g_vk_swapChainInfo.extent = extent;
    g_vk_swapChainInfo.imageCount = imageCount;

    // log it
    AP_LOG_DEBUG("vk: swap chain created successfully");
    AP_LOG_DEBUG("vk: swap chain image count: %u",
                 g_vk_swapChainInfo.imageCount);

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_swap_createImageViews(VkDevice device) {
    // sanity checks
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swap_allocator);
    AP_ASSERT(device != VK_NULL_HANDLE);
    AP_ASSERT(g_vk_swapChainInfo.swapChain != VK_NULL_HANDLE);
    AP_ASSERT(g_vk_swapChainInfo.imageCount > 0);
    AP_ASSERT(g_vk_swapChainInfo.images);

    // allocate memory for the image views
    apError err = ap_mem_malloc(
        g_vk_swap_allocator, (void**)&g_vk_swapChainInfo.imageViews,
        g_vk_swapChainInfo.imageCount * sizeof(VkImageView));
    if (err != AP_OK) {
        AP_RETURN_ERR(AP_ERR_VK_IMAGE_VIEW_CREATE,
                      "vk: failed to allocate memory for image views");
    }

    // create the image views
    // ----------------------
    for (size_t i = 0; i < g_vk_swapChainInfo.imageCount; i++) {
        VkImageViewCreateInfo createInfo = {0};
        createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        createInfo.image = g_vk_swapChainInfo.images[i];

        // The viewType and format fields specify how the image data should be
        // interpreted.
        createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        createInfo.format = g_vk_swapChainInfo.imageFormat;

        // The components field allows you to swizzle (mix) the color channels
        // around.
        createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;

        // The subresourceRange field describes what the image's purpose is and
        // which part of the image should be accessed. Our images will be used
        // as color targets without any mipmapping levels or multiple layers.
        createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        createInfo.subresourceRange.baseMipLevel = 0;
        createInfo.subresourceRange.levelCount = 1;
        createInfo.subresourceRange.baseArrayLayer = 0;
        createInfo.subresourceRange.layerCount = 1;

        // actually create the image views
        // --------------------------------
        if (vkCreateImageView(device, &createInfo, NULL,
                              &g_vk_swapChainInfo.imageViews[i]) !=
            VK_SUCCESS) {
            AP_RETURN_ERR(AP_ERR_VK_IMAGE_VIEW_CREATE,
                          "vk: failed to create image views");
        }
    }

    AP_LOG_DEBUG("vk: image views created successfully");

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_swap_init(apMemoryAllocator* allocator) {
    AP_ASSERT(allocator);

    // Set up the memory allocator
    g_vk_swap_allocator = allocator;

    // Set initialized flag
    g_vk_swap_init = true;

    return AP_OK;
}

// ---------------------------------------------------------
void ap_vk_swap_shutDown(VkDevice logicalDevice) {
    AP_LOG_DEBUG("vk: shutting down Vulkan swapchain submodule");

    // FIXME: doc me
    ap_vk_swap_cleanupSwapChain(logicalDevice);

    // FIXME: remove me
    // // Free framebuffers
    // if (g_vk_swapChainInfo.framebuffers) {
    //     for (apUInt32 i = 0; i < g_vk_swapChainInfo.imageCount; i++) {
    //         vkDestroyFramebuffer(logicalDevice,
    //                              g_vk_swapChainInfo.framebuffers[i], NULL);
    //     }
    //     AP_MEM_FREE(g_vk_swap_allocator, g_vk_swapChainInfo.framebuffers);
    // }

    // // Cleanup Vulkan swap chain
    // if (g_vk_swapChainInfo.swapChain != VK_NULL_HANDLE) {
    //     vkDestroySwapchainKHR(logicalDevice, g_vk_swapChainInfo.swapChain,
    //                           NULL);
    //     g_vk_swapChainInfo.swapChain = VK_NULL_HANDLE;
    // }

    // // Free image views
    // for (apUInt32 i = 0; i < g_vk_swapChainInfo.imageCount; i++) {
    //     vkDestroyImageView(logicalDevice, g_vk_swapChainInfo.imageViews[i],
    //                        NULL);
    // }
    // AP_MEM_FREE(g_vk_swap_allocator, g_vk_swapChainInfo.imageViews);

    // // Free swap chain images
    // AP_MEM_FREE(g_vk_swap_allocator, g_vk_swapChainInfo.images);

    // // Reset swap chain info
    // AP_MEM_ZERO(&g_vk_swapChainInfo, sizeof(g_vk_swapChainInfo));

    // Reset memory allocator
    g_vk_swap_allocator = NULL;

    // Reset initialized flag
    g_vk_swap_init = false;
}

// ---------------------------------------------------------
apUInt32 ap_vk_swap_getImageCount(void) {
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swap_allocator);
    AP_ASSERT(g_vk_swapChainInfo.imageCount > 0);
    return g_vk_swapChainInfo.imageCount;
}

// ---------------------------------------------------------
VkImageView* ap_vk_swap_getImageViews(void) {
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swap_allocator);
    AP_ASSERT(g_vk_swapChainInfo.imageViews != VK_NULL_HANDLE);
    return g_vk_swapChainInfo.imageViews;
}

// ---------------------------------------------------------
VkSwapchainKHR ap_vk_swap_getSwapChain(void) {
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swap_allocator);
    AP_ASSERT(g_vk_swapChainInfo.swapChain != VK_NULL_HANDLE);
    return g_vk_swapChainInfo.swapChain;
}

// ---------------------------------------------------------
apError ap_vk_swap_createFramebuffers(
    apVkSwapChainCreateFramebuffersParams* params) {
    // sanity checks
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swap_allocator);
    AP_ASSERT(params);
    AP_ASSERT(params->device != VK_NULL_HANDLE);
    AP_ASSERT(params->renderPass != VK_NULL_HANDLE);

    // allocate memory for the framebuffers
    apError err = ap_mem_malloc(
        g_vk_swap_allocator, (void**)&g_vk_swapChainInfo.framebuffers,
        g_vk_swapChainInfo.imageCount * sizeof(VkFramebuffer));
    if (err != AP_OK) {
        return err;
    }

    // create the framebuffers
    // -----------------------
    // The framebuffers are created for each image view in the swap chain.
    // The framebuffers are used to render the images to the screen.
    for (size_t i = 0; i < g_vk_swapChainInfo.imageCount; i++) {
        VkImageView attachments[] = {g_vk_swapChainInfo.imageViews[i]};

        VkFramebufferCreateInfo framebufferInfo = {0};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = params->renderPass;
        framebufferInfo.attachmentCount = 1;
        framebufferInfo.pAttachments = attachments;
        framebufferInfo.width = (g_vk_swapChainInfo.extent).width;
        framebufferInfo.height = (g_vk_swapChainInfo.extent).height;
        framebufferInfo.layers = 1;

        if (vkCreateFramebuffer(params->device, &framebufferInfo, NULL,
                                &g_vk_swapChainInfo.framebuffers[i]) !=
            VK_SUCCESS) {
            AP_RETURN_ERR(AP_ERR_VK_SWAPCHAIN_CREATE_FRAMEBUFFERS,
                          "vk: failed to create framebuffers");
        }
    }

    AP_LOG_DEBUG("vk: framebuffer(s) created successfully");

    return AP_OK;
}

// // ---------------------------------------------------------
VkFramebuffer* ap_vk_swap_getFramebuffers(void) {
    AP_ASSERT(g_vk_swap_init);
    AP_ASSERT(g_vk_swapChainInfo.framebuffers);
    return g_vk_swapChainInfo.framebuffers;
}
