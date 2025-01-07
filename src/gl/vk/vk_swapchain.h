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
 * vk_swapchain.h
 * ---------------
 * Vulkan: Swap chain management
 * ---------------
 * Ownership:
 * - A Vulkan swap chain
 * - A collection of Vulkan swap chain images
 * - A collection of Vulkan swap chain image views
 * - A Vulkan swap chain image format
 * - A Vulkan swap chain extent
 */

#ifndef AP_VK_SWAP_H
#define AP_VK_SWAP_H

#include <vulkan/vulkan.h>

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
// clang-format on

/**
 * @brief Parameters for creating Vulkan framebuffers in the pipeline.
 *
 * This structure contains the necessary parameters to create framebuffers
 * for a Vulkan pipeline, including the logical device, swap chain image views,
 * the number of swap chain images, and the swap chain extent.
 */
typedef struct apVkSwapChainCreateFramebuffersParams {
    VkDevice device;          // Vulkan logical device
    VkRenderPass renderPass;  // Vulkan render pass
} apVkSwapChainCreateFramebuffersParams;

/**
 * @struct apVkSwapChainSupportDetails
 * @brief Structure that holds details about swap chain support.
 *
 * This structure contains information about the swap chain support details
 * for a Vulkan surface. It includes the surface capabilities, available
 * formats, and present modes.
 *
 */
typedef struct apVkSwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;  // surface capabilities
    VkSurfaceFormatKHR* formats;            // available surface formats
    apUInt32 formatCount;            // number of available surface formats
    VkPresentModeKHR* presentModes;  // available present modes
    apUInt32 presentModeCount;       // number of available present modes
} apVkSwapChainSupportDetails;       // swap chain support details

/**
 * @struct apVkCreateSwapChainParams
 * @brief Parameters for creating a Vulkan swap chain.
 */
typedef struct apVkCreateSwapChainParams {
    apGfxCtx* ctx;                      // graphics context
    VkPhysicalDevice physicalDevice;    // Vulkan physical device
    VkDevice logicalDevice;             // Vulkan logical device
    VkSurfaceKHR surface;               // Vulkan surface
    apUInt32 graphicsQueueFamilyIndex;  // graphics queue family index
    apUInt32 presentQueueFamilyIndex;   // presentation queue family index
} apVkCreateSwapChainParams;            // create swap chain parameters

/**
 * @brief Parameters required to recreate a Vulkan swap chain.
 */
typedef struct apVkSwapChainRecreateParams {
    VkDevice device;                   /**< Vulkan logical device */
    VkPhysicalDevice physicalDevice;   /**< Vulkan physical device */
    apGfxCtx* ctx;                     /**< Graphics context */
    VkSurfaceKHR surface;              /**< Vulkan surface */
    apUInt32 graphicsQueueFamilyIndex; /**< Graphics queue family index */
    apUInt32 presentQueueFamilyIndex;  /**< Presentation queue family index */
    VkRenderPass renderPass;           /**< Vulkan render pass */
} apVkSwapChainRecreateParams;

/**
 * @brief Initializes the Vulkan swapchain submodule.
 *
 * This function sets up the Vulkan swapchain submodule using the provided
 * memory allocator.
 *
 * @param allocator A pointer to the memory allocator to be used for swapchain
 * initialization.
 * @return Returns an apError code indicating the success or failure of the
 * initialization.
 */
apError ap_vk_swap_init(apMemoryAllocator* allocator);

/**
 * @brief Shuts down the Vulkan swapchain.
 *
 * This function is responsible for properly shutting down and cleaning up
 * the Vulkan swapchain associated with the given logical device.
 *
 * @param logicalDevice The Vulkan logical device associated with the swapchain.
 */
void ap_vk_swap_shutDown(VkDevice logicalDevice);

/**
 * @brief Destroys the swap chain support details by freeing allocated memory.
 *
 * This function releases the memory allocated for the formats, present modes,
 * and the details structure itself using the specified allocator.
 *
 * @param details Pointer to the apVkSwapChainSupportDetails structure to be
 * destroyed.
 */
void ap_vk_swap_destroySwapChainSupportDetails(
    apVkSwapChainSupportDetails* details);

/**
 * @brief Queries the swap chain support details for a given Vulkan physical
 * device and surface.
 *
 * @param[out] details Pointer to a pointer that will be set to the swap chain
 * support details. Must be freed using
 * ap_vk_swap_destroySwapChainSupportDetails.
 * @param[in] device The Vulkan physical device to query.
 * @param[in] surface The Vulkan surface to query.
 * @return apError Error code indicating the success or failure of the
 * operation.
 */
apError ap_vk_swap_querySwapChainSupport(apVkSwapChainSupportDetails** details,
                                         VkPhysicalDevice device,
                                         VkSurfaceKHR surface);

/**
 * @brief Creates a Vulkan swap chain.
 *
 * This function initializes and creates a Vulkan swap chain using the provided
 * parameters.
 *
 * @param params A pointer to a structure containing the parameters required to
 * create the swap chain.
 * @return Returns an error code of type apError indicating the success or
 * failure of the swap chain creation.
 */
apError ap_vk_swap_createSwapChain(apVkCreateSwapChainParams* params);

/**
 * @brief Creates image views for the Vulkan swapchain.
 *
 * This function is responsible for creating image views for the images in the
 * Vulkan swapchain. Image views are required to use the images in the swapchain
 * as render targets.
 *
 * @param logicalDevice The Vulkan logical device that will be used to create
 * the image views.
 * @return Returns an apError code indicating the success or failure of the
 * operation.
 */
apError ap_vk_swap_createImageViews(VkDevice logicalDevice);

/**
 * @brief Retrieves the extent (width and height) of the Vulkan swapchain.
 *
 * This function returns the dimensions of the swapchain's images, which
 * are used for rendering. The extent is represented by a VkExtent2D
 * structure containing the width and height.
 *
 * @return VkExtent2D The extent of the swapchain.
 */
VkExtent2D ap_vk_swap_getExtent(void);

/**
 * @brief Retrieves the image format used by the Vulkan swapchain.
 *
 * This function returns the VkFormat that is used for the images in the
 * Vulkan swapchain. The VkFormat specifies the format and type of the
 * image data.
 *
 * @return VkFormat The format of the images in the swapchain.
 */
VkFormat ap_vk_swap_getImageFormat(void);

/**
 * @brief Retrieves the number of images in the Vulkan swapchain.
 *
 * This function returns the number of images in the Vulkan swapchain.
 *
 * @return apUInt32 The number of images in the swapchain.
 */
apUInt32 ap_vk_swap_getImageCount(void);

/**
 * @brief Retrieves the image views associated with the Vulkan swapchain.
 *
 * This function returns a pointer to an array of VkImage handles that represent
 * the image views used in the Vulkan swapchain. These image views are typically
 * used for rendering and presenting images to the screen.
 *
 * @return VkImage* Pointer to an array of VkImage handles.
 */
VkImageView* ap_vk_swap_getImageViews(void);

/**
 * @brief Retrieves the Vulkan swapchain.
 *
 * This function returns the Vulkan swapchain handle (VkSwapchainKHR)
 * that is currently in use.
 *
 * @return VkSwapchainKHR The handle to the Vulkan swapchain.
 */
VkSwapchainKHR ap_vk_swap_getSwapChain(void);

/**
 * @brief Retrieves the framebuffers associated with the Vulkan pipeline.
 *
 * This function returns a pointer to an array of VkFramebuffer objects that
 are
 * used in the Vulkan pipeline. The framebuffers are essential for rendering
 * operations as they represent the collection of attachments that a render
 pass
 * instance uses.
 *
 * @return VkFramebuffer* Pointer to the array of framebuffers.
 */
VkFramebuffer* ap_vk_swap_getFramebuffers(void);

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
apError ap_vk_swap_createFramebuffers(
    apVkSwapChainCreateFramebuffersParams* params);

/**
 * @brief Recreates the Vulkan swap chain with the specified parameters.
 *
 * This function is responsible for recreating the Vulkan swap chain using the
 * provided parameters. It is typically called when the swap chain needs to be
 * resized or reconfigured due to changes in the window size or other
 * conditions.
 *
 * @param params A pointer to a structure containing the parameters required
 *               to recreate the swap chain.
 * @return Returns an error code of type apError indicating the success or
 *         failure of the swap chain recreation.
 */
apError ap_vk_swap_recreateSwapChain(apVkSwapChainRecreateParams* params);

#endif  // !AP_VK_SWAP_H
