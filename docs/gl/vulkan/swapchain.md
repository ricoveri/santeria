# Vulkan: swapchain

Files: `src/gl/vk/vk_swapchain.h`, `src/gl/vk/vk_swapchain.c`. Internal; singleton state.

Owns the `VkSwapchainKHR`, its images, image views, the [depth image](#depth-image) and one framebuffer per image. Also answers "what does this surface support" for [device selection](devices.md#physical-device-selection). Related limit: `SN_GL_MAX_SWAPCHAIN_IMAGES` (8) in `limits.h` (the swapchain arrays themselves are heap allocated by actual image count).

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

```c
static struct {
    VkFormat       format;   // chosen once per device
    VkImage        image;
    VkDeviceMemory memory;
    VkImageView    view;
} g_vk_swapDepth;
```

Kept apart from `g_vk_swapChainInfo` so the depth format survives the zeroing in `cleanupSwapChain`. `sn_vk_swap_shutDown` zeroes it.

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

`sn_vk_swap_createFramebuffers`: one framebuffer per image view for the given render pass, sized to the swapchain extent, two attachments in render pass order: the image view (0, colour) and the shared depth view (1). Asserts the depth image exists. Error: `SN_ERR_VK_SWAPCHAIN_CREATE_FRAMEBUFFERS`. Depends on the render pass created by the [pipeline](pipeline.md), hence it runs after pipeline creation in `sn_vk_init`.

## Depth image

One depth image, shared by every framebuffer and every frame in flight. Sharing is safe because the render pass dependency orders each frame's depth writes after the previous frame's (see [pipeline](pipeline.md)).

- `sn_vk_swap_chooseDepthFormat(physicalDevice)` keeps the first of `VK_FORMAT_D32_SFLOAT`, `VK_FORMAT_D32_SFLOAT_S8_UINT`, `VK_FORMAT_D24_UNORM_S8_UINT` whose optimal-tiling features include `DEPTH_STENCIL_ATTACHMENT`. It runs once in `sn_vk_init`, before the render pass is built, because the render pass bakes the format in. Error: `SN_ERR_VK_DEPTH_CREATE` when none qualifies.
- `sn_vk_swap_createDepthResources(device, physicalDevice)` creates the image at the current swapchain extent: 2D, 1 mip, 1 layer, 1 sample, optimal tiling, usage `DEPTH_STENCIL_ATTACHMENT` only. Memory is `DEVICE_LOCAL`, picked with `sn_vk_dev_findMemoryType` ([devices](devices.md)). The view uses `ASPECT_DEPTH` only, even for a format with stencil. Errors: `SN_ERR_VK_DEPTH_CREATE` (image or view) and `SN_ERR_VK_MEMORY_ALLOC`. On failure nothing is left allocated.
- `cleanupSwapChain` destroys the view, image and memory right after the framebuffers. The format is kept.

## Recreation

Triggered by the draw loop when the surface is out of date, suboptimal, or the window was resized (see [draw](draw.md#swapchain-recreation)).

```mermaid
flowchart TD
    A[sn_vk_swap_recreateSwapChain] --> B[vkDeviceWaitIdle]
    B --> C[cleanupSwapChain: destroy framebuffers, depth image, swapchain, image views; free arrays; zero state]
    C --> D[createSwapChain]
    D --> E[createImageViews]
    E --> G[createDepthResources at the new extent]
    G --> F[createFramebuffers with the existing render pass]
```

Notes:
- The render pass and pipeline are **reused**: the pipeline uses the swapchain extent only through dynamic state/viewport at record time (see [pipeline](pipeline.md)); the surface format is assumed unchanged, and the depth format does not change.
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
| `void sn_vk_swap_shutDown(VkDevice logicalDevice)` | Destroys framebuffers, depth image, swapchain, views and arrays; forgets the depth format; clears allocator and flag. |
| `snError sn_vk_swap_querySwapChainSupport(snVkSwapChainSupportDetails **details, VkPhysicalDevice device, VkSurfaceKHR surface)` | Allocates and fills capabilities, formats, present modes. Free with `sn_vk_swap_destroySwapChainSupportDetails`. |
| `void sn_vk_swap_destroySwapChainSupportDetails(snVkSwapChainSupportDetails *details)` | Frees the arrays and the struct. |
| `snError sn_vk_swap_createSwapChain(snVkCreateSwapChainParams *params)` | See policy above. |
| `snError sn_vk_swap_createImageViews(VkDevice logicalDevice)` | Requires a created swapchain. |
| `snError sn_vk_swap_chooseDepthFormat(VkPhysicalDevice physicalDevice)` | Once per device, before the render pass. See [depth image](#depth-image). |
| `VkFormat sn_vk_swap_getDepthFormat(void)` | Asserts a format was chosen. |
| `snError sn_vk_swap_createDepthResources(VkDevice logicalDevice, VkPhysicalDevice physicalDevice)` | Requires a created swapchain and a chosen format. |
| `snError sn_vk_swap_createFramebuffers(snVkSwapChainCreateFramebuffersParams *params)` | Requires image views and the depth image. |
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
