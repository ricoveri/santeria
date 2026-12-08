# Vulkan: command pool and frame drawing

Files under `src/gl/vk/`:

| File | Role |
|------|------|
| `vk_command.{h,c}` | Owns the `VkCommandPool` |
| `vk_draw.{h,c}` | Command buffers, synchronization objects, frame begin / draw / end, resize/minimize handling |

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

## Frame algorithm

A frame is three calls, driven by `sn_gl_frameBegin` / `sn_gl_draw` / `sn_gl_frameEnd` ([GL](../README.md#frame-submission)). The GL side gathers every handle from the submodule getters on each begin and end and passes them in `snVkDrawFrameParams`. Frame state lives in file statics: `g_vk_draw_currentFrame` (frame slot), `g_vk_draw_imageIndex` (acquired image) and `g_vk_draw_frameOpen`.

```mermaid
flowchart TD
    B[frameBegin] --> M{window minimized?}
    M -- yes --> ZM[return WINDOW_MINIMIZED]
    M -- no --> W[vkWaitForFences inFlight of currentFrame]
    W --> Q{resized flag set?}
    Q -- no --> AC[vkAcquireNextImageKHR signal imageAvailable of currentFrame]
    Q -- yes --> RC
    AC -- OUT_OF_DATE --> RC[recreate swapchain, warn, return SWAPCHAIN_RECREATED]
    AC -- ok / SUBOPTIMAL --> R[vkResetCommandBuffer, begin, begin render pass clearing colour and depth, bind pipeline, bind descriptor set 0 of currentFrame, viewport, scissor]
    R --> O[frame open; GL pushes the default viewProj at offset 64]
    O --> V[pushConstants: viewProj at offset 64]
    V --> D
    O --> D[recordDraw: vkCmdPushConstants model at offset 0, bind VB and IB, vkCmdDrawIndexed]
    D --> D
    D --> V
    O --> E[frameEnd: end pass, end command buffer]
    D --> E
    E --> F[vkResetFences, vkQueueSubmit: wait imageAvailable, signal renderFinished imageIndex, signal fence]
    F --> P[vkQueuePresentKHR wait renderFinished imageIndex]
```

Details:
- The render pass begins with two clear values, in attachment order: black `(0, 0, 0, 1)` for colour and depth `1.0` (the far plane; stencil 0, unused).
- `sn_vk_draw_frameBegin` returns `SN_OK` only when the frame is open. `SN_ERR_VK_DRAW_WINDOW_MINIMIZED`, `SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED`, `SN_ERR_VK_DRAW_FRAME` (acquire failed, or `imageIndex >= 8`) and `SN_ERR_VK_COMMAND_BUFFER_REC_BEGIN` leave no frame open.
- The in-flight fence is reset in `sn_vk_draw_frameEnd`, right before the submit that signals it again. A frame that fails before submitting (or is skipped) never leaves an unsignaled fence that the next wait would hang on.
- Right after binding the pipeline, `sn_vk_draw_frameBegin` binds the descriptor set of `currentFrame` (`vkCmdBindDescriptorSets`, set 0, from `sn_vk_uniform_getSet`, layout from `snVkDrawFrameParams::pipelineLayout`). Each frame slot has its own light UBO, and the fence wait above guarantees the GPU is done with that slot's buffer, so GL can write it with `sn_vk_uniform_writeLight(sn_vk_draw_getCurrentFrame(), ...)` while the frame is open. See [uniform](uniform.md).
- `sn_vk_draw_getCurrentFrame()` returns the open frame's slot. `currentFrame` only advances in `sn_vk_draw_frameEnd`, so during a frame it is the slot that frame owns.
- `sn_vk_draw_pushConstants(layout, offset, size, data)` records `vkCmdPushConstants` (vertex stage) into the open frame's command buffer. Push constants stay in the command buffer until overwritten, so one push covers every later draw; they do not carry over to the next frame's command buffer. GL uses it for `viewProj` (offset 64): the default view (`sn_math_mat4fOrthographic(&m, -1, 1, -1, 1, -1, 1)`) right after `sn_gl_frameBegin`, then whatever `sn_gl_setViewProjection` sets.
- `sn_vk_draw_recordDraw(const snVkDrawCallParams *)` records `vkCmdPushConstants` (vertex stage, offset `SN_VK_PUSH_MODEL_OFFSET` = 0, `pushSize` bytes from `pushData`), binds `vertexBuffer` at binding 0 (offset 0) and `indexBuffer` as `VK_INDEX_TYPE_UINT16`, then `vkCmdDrawIndexed(indexCount, 1, 0, 0, 0)`. It takes raw handles and the pipeline layout, so `vk_draw` does not depend on `snGLMesh`.
- `sn_vk_draw_frameEnd` closes the frame and advances `currentFrame` (mod 2) before anything can fail, so a failed end does not wedge the next frame. Errors: `SN_ERR_VK_COMMAND_BUFFER_REC_END`; submit and present failures are `SN_ERR_VK_DRAW_FRAME`.
- Submit waits at `COLOR_ATTACHMENT_OUTPUT` stage.
- Present result: `OUT_OF_DATE` or `SUBOPTIMAL` set the resized flag (recreation happens on the next begin); other non-success results return `SN_ERR_VK_DRAW_FRAME`.

## Swapchain recreation

Triggers (all feed `g_vk_draw_framebufferResized`):

1. PAL window-resize event → `sn_vk_draw_windowResizeEventCallback` ([PAL core](../../pal/README.md#event-polling): resized or maximized).
2. `vkQueuePresentKHR` returned `OUT_OF_DATE`/`SUBOPTIMAL`.
3. `vkAcquireNextImageKHR` returned `OUT_OF_DATE` (this one triggers recreation immediately).

When set, the acquire is skipped, `sn_vk_swap_recreateSwapChain` runs ([swapchain](swapchain.md#recreation)) and `sn_vk_draw_frameBegin` returns without opening a frame. Success is reported as `SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED` (and logged at `WARN`); recreation failure is `SN_ERR_VK_DRAW_FRAME`. Both reach the caller of `sn_gl_frameBegin`, who skips the frame.

Windows are not user-resizable unless built with `SANTERIA_PAL_ENABLE_WINDOW_RESIZE` (see [PAL gfx](../../pal/gfx.md)); maximize/restore still produces resize events.

## Minimize handling

`sn_vk_draw_windowMinimizeEventCallback(snBool)` sets `g_vk_draw_windowMinimized`. While true, `sn_vk_draw_frameBegin` returns `SN_ERR_VK_DRAW_WINDOW_MINIMIZED` immediately (a zero-sized swapchain is not allowed). Both callbacks are registered in `sn_vk_draw_init` through `sn_pal_setWindowResizeEventCallback` / `sn_pal_setWindowMinimizeEventCallback`, and cleared when PAL shuts down.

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
    VkPipelineLayout pipelineLayout;   // bound with descriptor set 0
    VkRenderPass renderPass;
    VkExtent2D swapchainExtent;
    VkFramebuffer *swapchainFramebuffers;
    VkSwapchainKHR swapchain;
    VkSurfaceKHR surface;
    snPALGraphicsContext *ctx;
} snVkDrawFrameParams;

typedef struct snVkDrawCallParams {
    VkPipelineLayout layout;   // holds the push constant range
    VkBuffer vertexBuffer;     // snGLVertex, binding 0
    VkBuffer indexBuffer;      // uint16
    snUInt32 indexCount;
    const void *pushData;      // vertex stage, offset 0
    snUInt32 pushSize;
} snVkDrawCallParams;

snError sn_vk_draw_init(void);                       // sets init flag, registers PAL callbacks
void    sn_vk_draw_shutDown(VkDevice device);        // destroys semaphores and fences, resets frame state
snError sn_vk_draw_createCommandBuffers(VkDevice device, VkCommandPool commandPool);
snError sn_vk_draw_createSyncPrimitives(VkDevice device);
snError sn_vk_draw_frameBegin(const snVkDrawFrameParams *params);
snUInt32 sn_vk_draw_getCurrentFrame(void);           // slot of the open frame
void    sn_vk_draw_recordDraw(const snVkDrawCallParams *params);
void    sn_vk_draw_pushConstants(VkPipelineLayout layout, snUInt32 offset, snUInt32 size, const void *data);
snError sn_vk_draw_frameEnd(const snVkDrawFrameParams *params);
```

Static helpers: `sn_vk_draw_beginRecording`, `sn_vk_draw_submitCommandBuffer`, `sn_vk_draw_presentSwapchainImage`, `sn_vk_draw_acquireNextImageFromSwapChain`, `sn_vk_draw_destroySyncPrimitives`.

`sn_vk_draw_shutDown(device)` runs only if init ran and `device` is non-null. Command buffers are freed with their pool (`sn_vk_command_shutDown`). The frame semaphores and fences are destroyed here; `imageAvailable` and fence handles are not reset to `VK_NULL_HANDLE` afterwards (only `renderFinished` is), so a second init/shutdown cycle in one process would try to destroy stale handles.

`sn_vk_draw_shutDown` must run after `vkDeviceWaitIdle` (done in `sn_vk_shutDown`).
