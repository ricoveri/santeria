# Vulkan: command pool and frame drawing

Files under `src/gl/vk/`:

| File | Role |
|------|------|
| `vk_command.{h,c}` | Owns the `VkCommandPool` |
| `vk_draw.{h,c}` | Command buffers, synchronization objects, the per-frame loop, resize/minimize handling |

## Command pool (`vk_command`)

```c
snError       sn_vk_command_init(snMemoryAllocator *allocator);
void          sn_vk_command_shutDown(VkDevice device);
snError       sn_vk_command_createCommandPool(VkDevice device, snUInt32 queueFamilyIndex);
VkCommandPool sn_vk_command_getCommandPool(void);
```

One pool for the **graphics queue family**, created with `VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT` so each frame's buffer can be reset and re-recorded. Error: `SN_ERR_VK_COMMAND_POOL_CREATE`. `shutDown` destroys the pool.

## Frames in flight

`SN_GL_MAX_FRAMES_IN_FLIGHT` = 2 frames may be recorded/executing concurrently. Per-resource arrays in `vk_draw.c`:

| Resource | Count | Indexed by | Purpose |
|----------|-------|------------|---------|
| `VkCommandBuffer` | 2 | frame | Re-recorded each frame |
| `imageAvailable` semaphore | 2 | frame | Signaled by acquire, waited by submit |
| `inFlight` fence | 2 | frame | Signaled when the frame's GPU work ends; created **signaled** so the first wait does not hang |
| `renderFinished` semaphore | `SN_GL_MAX_SWAPCHAIN_IMAGES` (8) | **swapchain image index** | Signaled by submit, waited by present |

`renderFinished` is per image, not per frame: presentation of an image can still be pending on its semaphore after the frame's fence has signaled, so reusing a per-frame semaphore triggered validation errors (fixed in "resolve swapchain semaphore reuse validation errors"). All 8 are created regardless of the real image count; an `imageIndex >= 8` is rejected at runtime.

Creation functions (called during `sn_vk_init`, steps 11 and 12):

```c
snError sn_vk_draw_createCommandBuffers(VkDevice device, VkCommandPool commandPool);  // SN_ERR_VK_COMMAND_BUFFER_CREATE
snError sn_vk_draw_createSyncPrimitives(VkDevice device);                             // SN_ERR_VK_SYNC_PRIMITIVES_CREATE
```

## Per-frame algorithm

`sn_vk_draw_renderOneFrame(snVkDrawFrameParams *params)` (void; failures are logged, the frame is skipped). `sn_gl_renderOneFrame` gathers every handle from the submodule getters each call and passes them in `snVkDrawFrameParams`.

```mermaid
flowchart TD
    A[renderOneFrame] --> M{window minimized?}
    M -- yes --> Z[return]
    M -- no --> W[vkWaitForFences inFlight of currentFrame]
    W --> Q{resized flag set?}
    Q -- no --> AC[vkAcquireNextImageKHR signal imageAvailable of currentFrame]
    Q -- yes --> RC
    AC -- OUT_OF_DATE --> RC[recreate swapchain, warn, return: frame skipped]
    AC -- ok / SUBOPTIMAL --> R[vkResetFences, vkResetCommandBuffer]
    R --> REC[record commands]
    REC --> S[vkQueueSubmit: wait imageAvailable, signal renderFinished imageIndex, signal fence]
    S --> P[vkQueuePresentKHR wait renderFinished imageIndex]
    P --> N[currentFrame = currentFrame + 1 mod 2]
```

Details:
- `currentFrame` is a function-local `static`; it only advances after a fully successful frame.
- The fence is reset only **after** a successful acquire, so a skipped/recreated frame never leaves an unsignaled fence that nothing will signal.
- Recorded commands (`sn_vk_draw_recordCommandBuffer`): begin → begin render pass (framebuffer for `imageIndex`, clear colour opaque black) → bind pipeline → set viewport and scissor to the swapchain extent → bind `vertexBuffer` at binding 0 (offset 0) and `indexBuffer` as `VK_INDEX_TYPE_UINT16` → `vkCmdDrawIndexed(indexCount, 1, 0, 0, 0)` → end pass → end. The buffers and `indexCount` arrive in `snVkDrawFrameParams` / `snVkRecordCommandBufferParams` as raw handles, so `vk_draw` does not depend on `snGLMesh`. Errors: `SN_ERR_VK_COMMAND_BUFFER_REC_BEGIN`, `SN_ERR_VK_COMMAND_BUFFER_REC_END`.
- Submit waits at `COLOR_ATTACHMENT_OUTPUT` stage. Error: `SN_ERR_VK_DRAW_FRAME`.
- Present result: `OUT_OF_DATE` or `SUBOPTIMAL` set the resized flag (recreation happens next frame); other non-success results return `SN_ERR_VK_DRAW_FRAME` (logged).

## Swapchain recreation

Triggers (all feed `g_vk_draw_framebufferResized`):

1. PAL window-resize event → `sn_vk_draw_windowResizeEventCallback` ([PAL core](../../pal/README.md#event-polling): resized or maximized).
2. `vkQueuePresentKHR` returned `OUT_OF_DATE`/`SUBOPTIMAL`.
3. `vkAcquireNextImageKHR` returned `OUT_OF_DATE` (this one triggers recreation immediately).

When set, the acquire is skipped, `sn_vk_swap_recreateSwapChain` runs ([swapchain](swapchain.md#recreation)) and the frame returns early. Success is reported as `SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED` internally, which `renderOneFrame` logs at `WARN`; recreation failure is `SN_ERR_VK_DRAW_FRAME` at `ERROR`.

Windows are not user-resizable unless built with `SANTERIA_PAL_ENABLE_WINDOW_RESIZE` (see [PAL gfx](../../pal/gfx.md)); maximize/restore still produces resize events.

## Minimize handling

`sn_vk_draw_windowMinimizeEventCallback(snBool)` sets `g_vk_draw_windowMinimized`. While true, `renderOneFrame` returns immediately (a zero-sized swapchain is not allowed). Both callbacks are registered in `sn_vk_draw_init` through `sn_pal_setWindowResizeEventCallback` / `sn_pal_setWindowMinimizeEventCallback`, and cleared when PAL shuts down.

## API reference

```c
typedef struct snVkDrawFrameParams {
    VkDevice device;
    VkPhysicalDevice physicalDevice;
    VkQueue graphicsQueue;
    VkQueue presentQueue;
    snUInt32 graphicsQueueFamilyIndex;
    snUInt32 presentQueueFamilyIndex;
    VkPipeline graphicsPipeline;
    VkRenderPass renderPass;
    VkExtent2D swapchainExtent;
    VkFramebuffer *swapchainFramebuffers;
    VkSwapchainKHR swapchain;
    VkSurfaceKHR surface;
    snPALGraphicsContext *ctx;
} snVkDrawFrameParams;

typedef struct {
    snUInt32 imageIndex;
    VkRenderPass renderPass;
    VkExtent2D swapChainExtent;
    VkFramebuffer *swapChainFramebuffers;
    VkPipeline graphicsPipeline;
    VkCommandBuffer commandBuffer;
} snVkRecordCommandBufferParams;

snError sn_vk_draw_init(void);                       // sets init flag, registers PAL callbacks
void    sn_vk_draw_shutDown(VkDevice device);        // destroys semaphores and fences
snError sn_vk_draw_createCommandBuffers(VkDevice device, VkCommandPool commandPool);
snError sn_vk_draw_createSyncPrimitives(VkDevice device);
void    sn_vk_draw_renderOneFrame(snVkDrawFrameParams *params);
snError sn_vk_draw_recordCommandBuffer(snVkRecordCommandBufferParams *params);   // FIXME in header: short-lived
```

Static helpers: `sn_vk_draw_submitCommandBuffer`, `sn_vk_draw_presentSwapchainImage`, `sn_vk_draw_acquireNextImageFromSwapChain`, `sn_vk_draw_destroySyncPrimitives`.

`sn_vk_draw_shutDown(device)` runs only if init ran and `device` is non-null. Command buffers are freed with their pool (`sn_vk_command_shutDown`). The frame semaphores and fences are destroyed here; `imageAvailable` and fence handles are not reset to `VK_NULL_HANDLE` afterwards (only `renderFinished` is), so a second init/shutdown cycle in one process would try to destroy stale handles.

`sn_vk_draw_shutDown` must run after `vkDeviceWaitIdle` (done in `sn_vk_shutDown`).
