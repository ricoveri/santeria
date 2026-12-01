# Vulkan: swapchain

Files: `src/gl/vk/vk_swapchain.h`, `src/gl/vk/vk_swapchain.c`. Internal; singleton state.

Owns the `VkSwapchainKHR`, its images, image views and one framebuffer per image. Also answers "what does this surface support" for [device selection](devices.md#physical-device-selection). Related limit: `SN_GL_MAX_SWAPCHAIN_IMAGES` (8) in `limits.h` (the swapchain arrays themselves are heap allocated by actual image count).

## State

```c
static struct {
    VkSwapchainKHR swapChain;
    VkImage       *images;
    VkImageView   *imageViews;
    VkFormat       imageFormat;
    snUInt32       imageCount;
    VkExtent2D     extent;
    VkFramebuffer *framebuffers;
} g_vk_swapChainInfo;
```

Arrays are allocated from the swapchain allocator; handles are destroyed in `cleanupSwapChain`, which also zeroes the struct.

## Creation policy (`sn_vk_swap_createSwapChain`)

| Property | Choice |
|----------|--------|
| Surface format | `VK_FORMAT_B8G8R8A8_SRGB` + `VK_COLOR_SPACE_SRGB_NONLINEAR_KHR` if offered, else the first format the surface lists |
| Present mode | `VK_PRESENT_MODE_MAILBOX_KHR` if offered, else `FIFO` (logs a warning) |
| Extent | `capabilities.currentExtent` if the driver sets it; otherwise the window size in pixels (`sn_gfx_contextGetSize`) clamped to the min/max image extent (`SN_MATH_CLAMP`) |
| Image count | `minImageCount + 1`, capped by `maxImageCount` when non-zero |
| Usage | `VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT`, 1 array layer |
| Sharing | `CONCURRENT` across both queue families if graphics ≠ presentation family, else `EXCLUSIVE` |
| Transform / alpha | `capabilities.currentTransform`, `VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR`, `clipped = VK_TRUE` |
| `oldSwapchain` | always `VK_NULL_HANDLE` (the old one is destroyed first, see below) |

After creation it fetches the actual image handles (the driver may return more images than requested) and records format, extent and count. Errors: `SN_ERR_VK_SWAPCHAIN_CREATE`, allocator errors, or the error from `sn_gfx_contextGetSize`.

`sn_vk_swap_createImageViews`: one 2D colour view per image with identity swizzle, mip 0, layer 0. Error: `SN_ERR_VK_IMAGE_VIEW_CREATE`.

`sn_vk_swap_createFramebuffers`: one framebuffer per image view for the given render pass, sized to the swapchain extent, one attachment. Error: `SN_ERR_VK_SWAPCHAIN_CREATE_FRAMEBUFFERS`. Depends on the render pass created by the [pipeline](pipeline.md), hence it runs after pipeline creation in `sn_vk_init`.

## Recreation

Triggered by the draw loop when the surface is out of date, suboptimal, or the window was resized (see [draw](draw.md#swapchain-recreation)).

```mermaid
flowchart TD
    A[sn_vk_swap_recreateSwapChain] --> B[vkDeviceWaitIdle]
    B --> C[cleanupSwapChain: destroy framebuffers, swapchain, image views; free arrays; zero state]
    C --> D[createSwapChain]
    D --> E[createImageViews]
    E --> F[createFramebuffers with the existing render pass]
```

Notes:
- The render pass and pipeline are **reused**: the pipeline uses the swapchain extent only through dynamic state/viewport at record time (see [pipeline](pipeline.md)); the surface format is assumed unchanged.
- Because the old swapchain is destroyed before the new one is built, `oldSwapchain` is not used and the recreation briefly stalls the GPU (`vkDeviceWaitIdle`). This is deliberate simplicity.
- The semaphore/fence fallout of recreating is handled in `vk_draw`, not here. Recent fixes: "resolve swapchain semaphore reuse validation errors" and "log a recreated swapchain as a warning".
- Failure mid-way returns the error immediately with the state partially rebuilt.

## API reference

### Types

```c
typedef struct snVkSwapChainSupportDetails {
    VkSurfaceCapabilitiesKHR capabilities;
    VkSurfaceFormatKHR *formats;   snUInt32 formatCount;
    VkPresentModeKHR *presentModes; snUInt32 presentModeCount;
} snVkSwapChainSupportDetails;

typedef struct snVkCreateSwapChainParams {
    snPALGraphicsContext *ctx;
    VkPhysicalDevice physicalDevice;
    VkDevice logicalDevice;
    VkSurfaceKHR surface;
    snUInt32 graphicsQueueFamilyIndex;
    snUInt32 presentQueueFamilyIndex;
} snVkCreateSwapChainParams;

typedef struct snVkSwapChainRecreateParams {
    VkDevice device;
    VkPhysicalDevice physicalDevice;
    snPALGraphicsContext *ctx;
    VkSurfaceKHR surface;
    snUInt32 graphicsQueueFamilyIndex;
    snUInt32 presentQueueFamilyIndex;
    VkRenderPass renderPass;
} snVkSwapChainRecreateParams;

typedef struct snVkSwapChainCreateFramebuffersParams {
    VkDevice device;
    VkRenderPass renderPass;
} snVkSwapChainCreateFramebuffersParams;
```

### Functions

| Function | Notes |
|----------|-------|
| `snError sn_vk_swap_init(snMemoryAllocator *allocator)` | Store allocator, set flag. |
| `void sn_vk_swap_shutDown(VkDevice logicalDevice)` | Destroys framebuffers, swapchain, views and arrays; clears allocator and flag. |
| `snError sn_vk_swap_querySwapChainSupport(snVkSwapChainSupportDetails **details, VkPhysicalDevice device, VkSurfaceKHR surface)` | Allocates and fills capabilities, formats, present modes. Free with `sn_vk_swap_destroySwapChainSupportDetails`. |
| `void sn_vk_swap_destroySwapChainSupportDetails(snVkSwapChainSupportDetails *details)` | Frees the arrays and the struct. |
| `snError sn_vk_swap_createSwapChain(snVkCreateSwapChainParams *params)` | See policy above. |
| `snError sn_vk_swap_createImageViews(VkDevice logicalDevice)` | Requires a created swapchain. |
| `snError sn_vk_swap_createFramebuffers(snVkSwapChainCreateFramebuffersParams *params)` | Requires image views. |
| `snError sn_vk_swap_recreateSwapChain(snVkSwapChainRecreateParams *params)` | See flow above. |
| `VkExtent2D sn_vk_swap_getExtent(void)` | Current extent. |
| `VkFormat sn_vk_swap_getImageFormat(void)` | Asserts a format was set. |
| `snUInt32 sn_vk_swap_getImageCount(void)` | Asserts `> 0`. |
| `VkImageView *sn_vk_swap_getImageViews(void)` | Array of `imageCount` views. |
| `VkFramebuffer *sn_vk_swap_getFramebuffers(void)` | Array of `imageCount` framebuffers. |
| `VkSwapchainKHR sn_vk_swap_getSwapChain(void)` | Asserts non-null. |

### Known limitations

- `cleanupSwapChain` iterates `imageCount` image views unconditionally. If shutdown happens after `createSwapChain` succeeded but before `createImageViews` ran, `imageViews` is still `NULL` and the loop dereferences it.
- `sn_vk_swap_createSwapChain` leaks `images` on later failures and does not clear the stale `swapChain` handle if `vkGetSwapchainImagesKHR` allocation fails.
- The surface format choice does not verify the format is the same after recreation.
