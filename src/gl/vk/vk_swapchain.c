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
 * vk_swapchain.c
 * ---------------
 * Vulkan: Core functions
 */

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/memory/memory.h"
#include "santeria/log.h"
#include "santeria/math/math_numbers.h"
#include "santeria/pal/pal_gfx.h"
#include "gl/vk/vk_devices.h"
#include "gl/vk/vk_swapchain.h"
// clang-format on

// Swap chain preferred format and color space
#define SN_VK_SWAPCHAIN_SURF_FORMAT VK_FORMAT_B8G8R8A8_SRGB
#define SN_VK_SWAPCHAIN_SURF_COLOR_SPACE VK_COLOR_SPACE_SRGB_NONLINEAR_KHR

// According to Vulkan tutorial:
// ------------------------------
// In VK_PRESENT_MODE_MAILBOX_KHR, instead of blocking the application when the
// queue is full, the images that are already queued are simply replaced with
// the newer ones. This mode can be used to render frames as fast as possible
// while still avoiding tearing, resulting in fewer latency issues than standard
// vertical sync. If it's like this, that makes it the best present mode for
// games and other applications where low latency is important.
#define SN_VK_SWAPCHAIN_PRESENT_MODE VK_PRESENT_MODE_MAILBOX_KHR

// Memory allocator
static snMemoryAllocator* g_vk_swap_allocator = NULL;

// submodule initialization flag
static snBool g_vk_swap_init = false;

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
    snUInt32 imageCount;       // the number of images in the swap chain
    VkExtent2D extent;  // the extent (resolution in pixels, width and height)
    VkFramebuffer* framebuffers;  // the framebuffers
} g_vk_swapChainInfo = {0};

/**
 * @brief The depth attachment shared by every framebuffer.
 *
 * The image follows the swap chain extent, so it is destroyed and recreated
 * with the swap chain. The format is picked once (it is baked into the render
 * pass) and survives a recreate, which is why this is kept apart from
 * g_vk_swapChainInfo (zeroed by the cleanup).
 */
static struct {
    VkFormat format;        // depth format, chosen once per device
    VkImage image;          // the depth image
    VkDeviceMemory memory;  // memory bound to the depth image
    VkImageView view;       // view used as framebuffer attachment
} g_vk_swapDepth = {0};

// ---------------------------------------------------------
void sn_vk_swap_destroySwapChainSupportDetails(
    snVkSwapChainSupportDetails* details) {
    SN_MEM_FREE(g_vk_swap_allocator, details->formats);
    SN_MEM_FREE(g_vk_swap_allocator, details->presentModes);
    SN_MEM_FREE(g_vk_swap_allocator, details);
}

// ---------------------------------------------------------
snError sn_vk_swap_querySwapChainSupport(snVkSwapChainSupportDetails** details,
                                         VkPhysicalDevice device,
                                         VkSurfaceKHR surface) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swap_allocator);

    // get the surface capabilities
    // ----------------------------
    snError err = sn_mem_malloc(g_vk_swap_allocator, (void**)details,

                                sizeof(snVkSwapChainSupportDetails));
    if (err != SN_OK) {
        return err;
    }
    SN_MEM_ZERO(*details, sizeof(snVkSwapChainSupportDetails));
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface,
                                              &(*details)->capabilities);

    // get the surface formats
    // ----------------------------

    // 1. get the number of surface formats
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface,
                                         &(*details)->formatCount, NULL);

    // 2. get the surface formats
    if ((*details)->formatCount != 0) {
        snError err =
            sn_mem_malloc(g_vk_swap_allocator, (void**)&(*details)->formats,
                          (*details)->formatCount * sizeof(VkSurfaceFormatKHR));
        if (err != SN_OK) {
            sn_vk_swap_destroySwapChainSupportDetails(*details);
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
        snError err = sn_mem_malloc(
            g_vk_swap_allocator, (void**)&(*details)->presentModes,
            (*details)->presentModeCount * sizeof(VkPresentModeKHR));
        if (err != SN_OK) {
            sn_vk_swap_destroySwapChainSupportDetails(*details);
            return err;
        }
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface,
                                                  &(*details)->presentModeCount,
                                                  (*details)->presentModes);
    }

    return SN_OK;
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
static VkSurfaceFormatKHR sn_vk_swap_chooseSwapSurfaceFormat(
    const VkSurfaceFormatKHR* availableFormats, const snUInt32 formatCount) {
    // go through the available formats and choose the one that suits us best
    // we prefer a format that has a 32-bit BGRA color format with sRGB
    // otherwise, we just choose the first one if we can't find a suitable one
    for (snUInt32 i = 0; i < formatCount; i++) {
        if (availableFormats[i].format == SN_VK_SWAPCHAIN_SURF_FORMAT &&
            availableFormats[i].colorSpace ==
                SN_VK_SWAPCHAIN_SURF_COLOR_SPACE) {
            return availableFormats[i];
        }
    }

    return availableFormats[0];
}

// ---------------------------------------------------------
VkExtent2D sn_vk_swap_getExtent(void) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swap_allocator);
    return g_vk_swapChainInfo.extent;
}

// ---------------------------------------------------------
VkFormat sn_vk_swap_getImageFormat(void) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swap_allocator);
    SN_ASSERT(g_vk_swapChainInfo.imageFormat);
    return g_vk_swapChainInfo.imageFormat;
}

/**
 * @brief Chooses the swapchain present mode from the available modes.
 *
 * This function iterates through the list of available present modes and
 * selects the preferred present mode defined by SN_VK_SWAPCHAIN_PRESENT_MODE.
 * If the preferred mode is not found, it defaults to VK_PRESENT_MODE_FIFO_KHR.
 *
 * @param availableModes A pointer to an array of available VkPresentModeKHR
 * modes.
 * @param modeCount The number of available present modes.
 * @return The chosen VkPresentModeKHR.
 */
static VkPresentModeKHR sn_vk_swap_chooseSwapPresentMode(
    const VkPresentModeKHR* availableModes, const snUInt32 modeCount) {
    for (snUInt32 i = 0; i < modeCount; i++) {
        if (availableModes[i] == SN_VK_SWAPCHAIN_PRESENT_MODE) {
            return availableModes[i];
        }
    }
    SN_LOG_WARN(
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
 * @return snError Returns SN_OK on success, or an appropriate error code on
 * failure.
 *
 * The function first checks if the current extent is already set (i.e., not
 * equal to UINT32_MAX). If it is set, it directly assigns the current extent to
 * the provided extent pointer. Otherwise, it retrieves the size of the context
 * (in pixels) and clamps the width and height to the minimum and maximum
 * extents specified in the surface capabilities.
 */
static snError sn_vk_swap_chooseSwapExtent(
    snPALGraphicsContext* ctx, const VkSurfaceCapabilitiesKHR* capabilities,
    VkExtent2D* extent) {
    if (capabilities->currentExtent.width !=
        UINT32_MAX) {  // if the current extent is already set
        *extent = capabilities->currentExtent;
    } else {
        snInt32 width;
        snInt32 height;

        // get the size of the context (in pixels)
        snError err = sn_gfx_contextGetSize(ctx, &width, &height);
        if (err != SN_OK) {
            return err;
        }

        VkExtent2D actualExtent = {(snUInt32)(width), (snUInt32)(height)};

        // clamp the width and height to the min and max extents
        actualExtent.width = SN_MATH_CLAMP(actualExtent.width,
                                           capabilities->minImageExtent.width,
                                           capabilities->maxImageExtent.width);

        actualExtent.height = SN_MATH_CLAMP(
            actualExtent.height, capabilities->minImageExtent.height,
            capabilities->maxImageExtent.height);

        *extent = actualExtent;
    }

    return SN_OK;
}

// Destroys the depth view, image and memory. The format is kept. Safe to call
// when they were never created or only partially created.
static void sn_vk_swap_destroyDepthResources(VkDevice logicalDevice) {
    if (g_vk_swapDepth.view != VK_NULL_HANDLE) {
        vkDestroyImageView(logicalDevice, g_vk_swapDepth.view, NULL);
        g_vk_swapDepth.view = VK_NULL_HANDLE;
    }
    if (g_vk_swapDepth.image != VK_NULL_HANDLE) {
        vkDestroyImage(logicalDevice, g_vk_swapDepth.image, NULL);
        g_vk_swapDepth.image = VK_NULL_HANDLE;
    }
    if (g_vk_swapDepth.memory != VK_NULL_HANDLE) {
        vkFreeMemory(logicalDevice, g_vk_swapDepth.memory, NULL);
        g_vk_swapDepth.memory = VK_NULL_HANDLE;
    }
}

// ---------------------------------------------------------
snError sn_vk_swap_chooseDepthFormat(VkPhysicalDevice physicalDevice) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(physicalDevice != VK_NULL_HANDLE);

    // In order of preference. D32_SFLOAT has the best precision and no
    // stencil; the other two are fallbacks every desktop GPU supports at
    // least one of.
    static const VkFormat k_candidates[] = {
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D32_SFLOAT_S8_UINT,
        VK_FORMAT_D24_UNORM_S8_UINT,
    };

    for (size_t i = 0; i < sizeof(k_candidates) / sizeof(k_candidates[0]);
         i++) {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(physicalDevice, k_candidates[i],
                                            &props);
        if ((props.optimalTilingFeatures &
             VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0) {
            g_vk_swapDepth.format = k_candidates[i];
            SN_LOG_DEBUG("vk: depth format: %s",
                         string_VkFormat(g_vk_swapDepth.format));
            return SN_OK;
        }
    }

    SN_RETURN_ERR(SN_ERR_VK_DEPTH_CREATE,
                  "vk: no supported depth attachment format");
}

// ---------------------------------------------------------
VkFormat sn_vk_swap_getDepthFormat(void) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swapDepth.format != VK_FORMAT_UNDEFINED);
    return g_vk_swapDepth.format;
}

// ---------------------------------------------------------
snError sn_vk_swap_createDepthResources(VkDevice logicalDevice,
                                        VkPhysicalDevice physicalDevice) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(logicalDevice != VK_NULL_HANDLE);
    SN_ASSERT(physicalDevice != VK_NULL_HANDLE);
    SN_ASSERT(g_vk_swapDepth.format != VK_FORMAT_UNDEFINED);
    SN_ASSERT(g_vk_swapDepth.image == VK_NULL_HANDLE);
    SN_ASSERT(g_vk_swapChainInfo.extent.width > 0);
    SN_ASSERT(g_vk_swapChainInfo.extent.height > 0);

    // 1. The image: same size as the swap chain images, one sample, only
    // ever used as the depth attachment (never sampled or copied).
    VkImageCreateInfo imageInfo = {0};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = g_vk_swapDepth.format;
    imageInfo.extent.width = g_vk_swapChainInfo.extent.width;
    imageInfo.extent.height = g_vk_swapChainInfo.extent.height;
    imageInfo.extent.depth = 1;
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    VkResult res =
        vkCreateImage(logicalDevice, &imageInfo, NULL, &g_vk_swapDepth.image);
    if (res != VK_SUCCESS) {
        g_vk_swapDepth.image = VK_NULL_HANDLE;
        SN_RETURN_ERR(SN_ERR_VK_DEPTH_CREATE,
                      "vk: failed to create depth image: %s",
                      string_VkResult(res));
    }

    // 2. Device-local memory for it
    VkMemoryRequirements memReqs;
    vkGetImageMemoryRequirements(logicalDevice, g_vk_swapDepth.image, &memReqs);

    snUInt32 typeIndex = 0;
    if (!sn_vk_dev_findMemoryType(physicalDevice, memReqs.memoryTypeBits,
                                  VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                                  &typeIndex)) {
        sn_vk_swap_destroyDepthResources(logicalDevice);
        SN_RETURN_ERR(SN_ERR_VK_MEMORY_ALLOC,
                      "vk: no device-local memory type for the depth image");
    }

    VkMemoryAllocateInfo allocInfo = {0};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memReqs.size;
    allocInfo.memoryTypeIndex = typeIndex;

    res = vkAllocateMemory(logicalDevice, &allocInfo, NULL,
                           &g_vk_swapDepth.memory);
    if (res != VK_SUCCESS) {
        g_vk_swapDepth.memory = VK_NULL_HANDLE;
        sn_vk_swap_destroyDepthResources(logicalDevice);
        SN_RETURN_ERR(SN_ERR_VK_MEMORY_ALLOC,
                      "vk: failed to allocate %llu bytes for the depth image: "
                      "%s",
                      (unsigned long long)memReqs.size, string_VkResult(res));
    }

    res = vkBindImageMemory(logicalDevice, g_vk_swapDepth.image,
                            g_vk_swapDepth.memory, 0);
    if (res != VK_SUCCESS) {
        sn_vk_swap_destroyDepthResources(logicalDevice);
        SN_RETURN_ERR(SN_ERR_VK_MEMORY_ALLOC,
                      "vk: failed to bind depth image memory: %s",
                      string_VkResult(res));
    }

    // 3. The view the framebuffers attach. Only the depth aspect is used,
    // even when the format also carries stencil.
    VkImageViewCreateInfo viewInfo = {0};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = g_vk_swapDepth.image;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = g_vk_swapDepth.format;
    viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;

    res =
        vkCreateImageView(logicalDevice, &viewInfo, NULL, &g_vk_swapDepth.view);
    if (res != VK_SUCCESS) {
        g_vk_swapDepth.view = VK_NULL_HANDLE;
        sn_vk_swap_destroyDepthResources(logicalDevice);
        SN_RETURN_ERR(SN_ERR_VK_DEPTH_CREATE,
                      "vk: failed to create depth image view: %s",
                      string_VkResult(res));
    }

    SN_LOG_DEBUG("vk: depth image created (%ux%u)",
                 g_vk_swapChainInfo.extent.width,
                 g_vk_swapChainInfo.extent.height);

    return SN_OK;
}

// ---------------------------------------------------------
static snError sn_vk_swap_cleanupSwapChain(VkDevice logicalDevice) {
    SN_LOG_DEBUG("vk: cleaning up swap chain");
    // Free framebuffers
    // -----------------
    if (g_vk_swapChainInfo.framebuffers) {
        for (snUInt32 i = 0; i < g_vk_swapChainInfo.imageCount; i++) {
            vkDestroyFramebuffer(logicalDevice,
                                 g_vk_swapChainInfo.framebuffers[i], NULL);
        }
        SN_MEM_FREE(g_vk_swap_allocator, g_vk_swapChainInfo.framebuffers);
    }
    SN_LOG_DEBUG("vk: framebuffers destroyed successfully");

    // Free depth resources
    // --------------------
    sn_vk_swap_destroyDepthResources(logicalDevice);

    // Cleanup Vulkan swap chain
    // -------------------------
    if (g_vk_swapChainInfo.swapChain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(logicalDevice, g_vk_swapChainInfo.swapChain,
                              NULL);
        g_vk_swapChainInfo.swapChain = VK_NULL_HANDLE;
    }
    SN_LOG_DEBUG("vk: swap chain destroyed successfully");

    // Free image views
    // ----------------
    for (snUInt32 i = 0; i < g_vk_swapChainInfo.imageCount; i++) {
        vkDestroyImageView(logicalDevice, g_vk_swapChainInfo.imageViews[i],
                           NULL);
    }
    SN_LOG_DEBUG("vk: image views destroyed successfully");

    // Free swap chain image views
    // ---------------------------
    SN_MEM_FREE(g_vk_swap_allocator, g_vk_swapChainInfo.imageViews);
    g_vk_swapChainInfo.imageCount = 0;

    // Free swap chain images
    // ----------------------
    SN_MEM_FREE(g_vk_swap_allocator, g_vk_swapChainInfo.images);

    // Reset swap chain info
    // ---------------------------
    SN_MEM_ZERO(&g_vk_swapChainInfo, sizeof(g_vk_swapChainInfo));

    return SN_OK;
}

// ---------------------------------------------------------
snError sn_vk_swap_recreateSwapChain(snVkSwapChainRecreateParams* params) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swap_allocator);
    SN_ASSERT(params->device != VK_NULL_HANDLE);
    SN_ASSERT(params->physicalDevice != VK_NULL_HANDLE);
    SN_ASSERT(params->ctx);
    SN_ASSERT(params->surface != VK_NULL_HANDLE);
    SN_ASSERT(params->renderPass != VK_NULL_HANDLE);
    SN_ASSERT(g_vk_swapChainInfo.swapChain != VK_NULL_HANDLE);

    SN_LOG_DEBUG("vk: recreating swap chain");

    // wait for the device to finish
    vkDeviceWaitIdle(params->device);

    snError err = SN_OK;

    // cleanup the swap chain
    // ----------------------
    sn_vk_swap_cleanupSwapChain(params->device);

    // recreate swap chain
    // -------------------
    err = sn_vk_swap_createSwapChain(&(snVkCreateSwapChainParams){
        .ctx = params->ctx,
        .physicalDevice = params->physicalDevice,
        .logicalDevice = params->device,
        .surface = params->surface,
        .graphicsQueueFamilyIndex = params->graphicsQueueFamilyIndex,
        .presentQueueFamilyIndex = params->presentQueueFamilyIndex,
    });
    if (err != SN_OK) {
        return err;
    }

    SN_LOG_DEBUG("vk: swap chain recreated successfully");

    // recreate image views
    // --------------------
    err = sn_vk_swap_createImageViews(params->device);
    if (err != SN_OK) {
        return err;
    }

    SN_LOG_DEBUG("vk: image views recreated successfully");

    // recreate the depth image at the new extent
    // ------------------------------------------
    err =
        sn_vk_swap_createDepthResources(params->device, params->physicalDevice);
    if (err != SN_OK) {
        return err;
    }

    // recreate framebuffers
    // ---------------------
    err =
        sn_vk_swap_createFramebuffers(&(snVkSwapChainCreateFramebuffersParams){
            .device = params->device,
            .renderPass = params->renderPass,
        });
    if (err != SN_OK) {
        return err;
    }

    SN_LOG_DEBUG("vk: framebuffers recreated successfully");

    return SN_OK;
}

// ---------------------------------------------------------
snError sn_vk_swap_createSwapChain(snVkCreateSwapChainParams* params) {
    // sanity checks
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swap_allocator);
    SN_ASSERT(params->ctx);
    SN_ASSERT(params->physicalDevice);
    SN_ASSERT(params->surface);

    // query the swapchain support details
    snVkSwapChainSupportDetails* details = NULL;
    snError err = sn_vk_swap_querySwapChainSupport(
        &details, params->physicalDevice, params->surface);
    if (err != SN_OK) {
        return err;
    }

    // get the preferred surface format, present mode and extent
    // ---------------------------------------------------------

    // surface format
    VkSurfaceFormatKHR surfaceFormat = sn_vk_swap_chooseSwapSurfaceFormat(
        details->formats, details->formatCount);
    SN_LOG_DEBUG("vk: swap chain image format: %s",
                 string_VkFormat(surfaceFormat.format));
    SN_LOG_DEBUG("vk: swap chain color space: %s",
                 string_VkColorSpaceKHR(surfaceFormat.colorSpace));

    // present mode
    VkPresentModeKHR presentMode = sn_vk_swap_chooseSwapPresentMode(
        details->presentModes, details->presentModeCount);
    SN_LOG_DEBUG("vk: swap chain present mode: %s",
                 string_VkPresentModeKHR(presentMode));

    // extent (resolution)
    VkExtent2D extent;
    err = sn_vk_swap_chooseSwapExtent(params->ctx, &details->capabilities,
                                      &extent);
    if (err != SN_OK) {
        sn_vk_swap_destroySwapChainSupportDetails(details);
        return err;
    }
    SN_LOG_DEBUG("vk: swap chain extent: %ux%u", extent.width, extent.height);

    // get the number of images in the swap chain
    // ------------------------------------------
    snUInt32 imageCount = details->capabilities.minImageCount + 1;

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
    snUInt32 queueFamilyIndices[] = {params->graphicsQueueFamilyIndex,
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
    SN_LOG_DEBUG("vk: swap chain image sharing mode: %s",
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
        SN_LOG_ERROR("vk: failed to create swap chain");
        sn_vk_swap_destroySwapChainSupportDetails(details);
        SN_RETURN_ERR(SN_ERR_VK_SWAPCHAIN_CREATE,
                      "vk: failed to create swap chain");
    }

    // free the swapchain support details
    sn_vk_swap_destroySwapChainSupportDetails(details);

    // Retrieving the swap chain images
    // --------------------------------
    // In this step, we retrieve the swap chain images and store them in the
    // g_vk_swapChainInfo.images array.
    // These images will be used to render stuff :).

    // 1. get the number of images in the swap chain
    vkGetSwapchainImagesKHR(params->logicalDevice, g_vk_swapChainInfo.swapChain,
                            &imageCount, NULL);

    // 2. Allocate memory for the images
    err = sn_mem_malloc(g_vk_swap_allocator, (void**)&g_vk_swapChainInfo.images,
                        imageCount * sizeof(VkImage));
    if (err != SN_OK) {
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
    SN_LOG_DEBUG("vk: swap chain created successfully");
    SN_LOG_DEBUG("vk: swap chain image count: %u",
                 g_vk_swapChainInfo.imageCount);

    return SN_OK;
}

// ---------------------------------------------------------
snError sn_vk_swap_createImageViews(VkDevice device) {
    // sanity checks
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swap_allocator);
    SN_ASSERT(device != VK_NULL_HANDLE);
    SN_ASSERT(g_vk_swapChainInfo.swapChain != VK_NULL_HANDLE);
    SN_ASSERT(g_vk_swapChainInfo.imageCount > 0);
    SN_ASSERT(g_vk_swapChainInfo.images);

    // allocate memory for the image views
    snError err = sn_mem_malloc(
        g_vk_swap_allocator, (void**)&g_vk_swapChainInfo.imageViews,
        g_vk_swapChainInfo.imageCount * sizeof(VkImageView));
    if (err != SN_OK) {
        SN_RETURN_ERR(SN_ERR_VK_IMAGE_VIEW_CREATE,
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
            SN_RETURN_ERR(SN_ERR_VK_IMAGE_VIEW_CREATE,
                          "vk: failed to create image views");
        }
    }

    SN_LOG_DEBUG("vk: image views created successfully");

    return SN_OK;
}

// ---------------------------------------------------------
snError sn_vk_swap_init(snMemoryAllocator* allocator) {
    SN_ASSERT(allocator);

    // Set up the memory allocator
    g_vk_swap_allocator = allocator;

    // Set initialized flag
    g_vk_swap_init = true;

    return SN_OK;
}

// ---------------------------------------------------------
void sn_vk_swap_shutDown(VkDevice logicalDevice) {
    SN_LOG_DEBUG("vk: shutting down Vulkan swapchain submodule");

    // Cleanup swap chain (depth resources included)
    sn_vk_swap_cleanupSwapChain(logicalDevice);

    // Forget the depth format: it belongs to this device
    SN_MEM_ZERO(&g_vk_swapDepth, sizeof(g_vk_swapDepth));

    // Reset memory allocator
    g_vk_swap_allocator = NULL;

    // Reset initialized flag
    g_vk_swap_init = false;
}

// ---------------------------------------------------------
snUInt32 sn_vk_swap_getImageCount(void) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swap_allocator);
    SN_ASSERT(g_vk_swapChainInfo.imageCount > 0);
    return g_vk_swapChainInfo.imageCount;
}

// ---------------------------------------------------------
VkImageView* sn_vk_swap_getImageViews(void) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swap_allocator);
    SN_ASSERT(g_vk_swapChainInfo.imageViews != VK_NULL_HANDLE);
    return g_vk_swapChainInfo.imageViews;
}

// ---------------------------------------------------------
VkSwapchainKHR sn_vk_swap_getSwapChain(void) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swap_allocator);
    SN_ASSERT(g_vk_swapChainInfo.swapChain != VK_NULL_HANDLE);
    return g_vk_swapChainInfo.swapChain;
}

// ---------------------------------------------------------
snError sn_vk_swap_createFramebuffers(
    snVkSwapChainCreateFramebuffersParams* params) {
    // sanity checks
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swap_allocator);
    SN_ASSERT(params);
    SN_ASSERT(params->device != VK_NULL_HANDLE);
    SN_ASSERT(params->renderPass != VK_NULL_HANDLE);
    SN_ASSERT(g_vk_swapDepth.view != VK_NULL_HANDLE);

    // allocate memory for the framebuffers
    snError err = sn_mem_malloc(
        g_vk_swap_allocator, (void**)&g_vk_swapChainInfo.framebuffers,
        g_vk_swapChainInfo.imageCount * sizeof(VkFramebuffer));
    if (err != SN_OK) {
        return err;
    }

    // create the framebuffers
    // -----------------------
    // The framebuffers are created for each image view in the swap chain.
    // The framebuffers are used to render the images to the screen.
    for (size_t i = 0; i < g_vk_swapChainInfo.imageCount; i++) {
        // The order matches the render pass: 0 = color, 1 = depth. Every
        // framebuffer shares the one depth image.
        VkImageView attachments[] = {g_vk_swapChainInfo.imageViews[i],
                                     g_vk_swapDepth.view};

        VkFramebufferCreateInfo framebufferInfo = {0};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = params->renderPass;
        framebufferInfo.attachmentCount =
            (snUInt32)(sizeof(attachments) / sizeof(attachments[0]));
        framebufferInfo.pAttachments = attachments;
        framebufferInfo.width = (g_vk_swapChainInfo.extent).width;
        framebufferInfo.height = (g_vk_swapChainInfo.extent).height;
        framebufferInfo.layers = 1;

        if (vkCreateFramebuffer(params->device, &framebufferInfo, NULL,
                                &g_vk_swapChainInfo.framebuffers[i]) !=
            VK_SUCCESS) {
            SN_RETURN_ERR(SN_ERR_VK_SWAPCHAIN_CREATE_FRAMEBUFFERS,
                          "vk: failed to create framebuffers");
        }
    }

    SN_LOG_DEBUG("vk: framebuffer(s) created successfully");

    return SN_OK;
}

// // ---------------------------------------------------------
VkFramebuffer* sn_vk_swap_getFramebuffers(void) {
    SN_ASSERT(g_vk_swap_init);
    SN_ASSERT(g_vk_swapChainInfo.framebuffers);
    return g_vk_swapChainInfo.framebuffers;
}
