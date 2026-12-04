# Graphics Library (GL, the renderer)

A Vulkan renderer. Its public surface is `santeria/gl/gl_core.h` (init, shutdown, frame) and `santeria/gl/gl_mesh.h` (meshes); everything under `src/gl/` other than those headers is internal. Today it renders **one vertex-colored triangle** to a window, from a built-in mesh. Callers can create meshes and upload them to the GPU, but cannot draw them yet; there are no textures, descriptors, depth buffer or scene API.

| Page | Covers |
|------|--------|
| This page | Public API, architecture, lifecycle |
| [mesh](mesh.md) | Meshes: vertex layout, creation, upload, destruction (`gl_mesh`, `vk_buffer`) |
| [vulkan/instance](vulkan/instance.md) | `vk_core`, instance, layers, extensions, debug messenger, surface |
| [vulkan/devices](vulkan/devices.md) | Physical device selection, logical device, queues |
| [vulkan/swapchain](vulkan/swapchain.md) | Swapchain, image views, framebuffers, recreation |
| [vulkan/pipeline](vulkan/pipeline.md) | Render pass, graphics pipeline, shaders (shaderc) |
| [vulkan/draw](vulkan/draw.md) | Command pool/buffers, frames in flight, sync, per-frame loop |

Sources: `include/santeria/gl/gl_core.h`, `src/gl/gl_core.c`, `src/gl/vk/*`.
Depends on: [PAL](../pal/README.md) (window, surface, events), [Memory](../Memory.md), [Core](../Core.md).

## Public API

```c
typedef struct snGLInitParams {
    snMemoryAllocator *allocator;   // required; shared by every Vulkan submodule
} snGLInitParams;

snError sn_gl_init(snGLInitParams *params);
void    sn_gl_shutDown(void);
void    sn_gl_renderOneFrame(void);
```

### `sn_gl_init`

Asserts `params`, the allocator, and `sn_pal_wasInit()`. Then:

1. Creates a PAL graphics context with `enable_gl = true` and shows it. **The window is fixed at 800×600 titled "Example Window"** (`FIXME` in `gl_core.c`). Errors are forwarded from PAL (`SN_ERR_PAL_GFX_CTX_NEW`, `SN_ERR_PAL_GFX_CTX_SHOW`).
2. Calls `sn_vk_init` with the same allocator for all six submodule slots (see [instance](vulkan/instance.md#core-vk_core) for the sequence). Vulkan errors are `SN_ERR_VK_*` ([Core](../Core.md#errors-errorh-errorc)).
3. Marks the renderer initialized, then creates the **built-in triangle mesh** (`g_gl_triangle` in `gl_core.c`) with `sn_gl_meshNew`: three clip-space vertices, red, green and blue, wound clockwise on screen to match the pipeline's front face. It is temporary: it goes away once the frame API (`sn_gl_frameBegin` / `sn_gl_draw` / `sn_gl_frameEnd`) lets callers draw their own meshes.

On failure the caller should still call `sn_gl_shutDown`; every submodule tolerates partial initialization.

### `sn_gl_shutDown`

Destroys the built-in triangle mesh first (while the device and the "initialized" flag still exist), then `sn_vk_shutDown()` (the Vulkan surface must be destroyed before the native window), then destroys the PAL context, then clears the allocator. Destroy every [mesh](mesh.md) before calling it: mesh buffers belong to the logical device that shutdown destroys.

### `sn_gl_renderOneFrame`

Gathers the current handles from the device, pipeline, swapchain and surface getters, plus the built-in triangle's vertex buffer, index buffer and index count, into an `snVkDrawFrameParams` and calls `sn_vk_draw_renderOneFrame`. It returns nothing: errors are logged and the frame is skipped. Call once per loop iteration after `sn_pal_pollEvents`. Frame pacing is determined by the swapchain present mode (mailbox if available, else FIFO/vsync).

## Architecture

```mermaid
flowchart TD
    GL[gl_core.c] --> CORE[vk_core: bootstrap + instance]
    CORE --> EXT[vk_extensions / vk_layers / vk_debug]
    CORE --> SURF[vk_window_surface]
    CORE --> DEV[vk_devices]
    CORE --> SWAP[vk_swapchain]
    CORE --> PIPE[vk_pipeline + vk_shader]
    CORE --> CMD[vk_command]
    CORE --> DRAW[vk_draw]
    SURF -. SDL surface .-> PALV[pal_vulkan]
    EXT -. SDL extensions .-> PALV
    DEV --> SWAP
    PIPE --> SWAP
    DRAW --> SWAP
    DRAW -. resize / minimize callbacks .-> PALC[pal_core]
```

Design points:
- **Singleton submodules.** Each `vk_*.c` keeps its state in file-static globals and exposes `sn_vk_<name>_init / shutDown` plus getters; submodules receive what they need via init params or getter calls rather than a shared context struct. One renderer, one window, one device per process.
- **Allocators.** Per-submodule allocators exist in `snVkInitParams` for leak isolation; `gl_core.c` currently passes one allocator everywhere.
- **Error model.** Same as the rest of the engine: `snError` plus `sn_err_getLastError`. Per-frame failures are logged instead of returned.
- **Validation.** Debug builds enable `VK_LAYER_KHRONOS_validation` and fail init if it is not installed ([instance](vulkan/instance.md#layers-vk_layers)).
- **Vulkan version.** Instance `apiVersion` is 1.0; device features are not enabled; the render-pass (not dynamic rendering) API is used.
- **Limits** (`limits.h`): `SN_GL_MAX_FRAMES_IN_FLIGHT` = 2, `SN_GL_MAX_SWAPCHAIN_IMAGES` = 8.

## Lifecycle and frame

```mermaid
sequenceDiagram
    participant App
    participant GL as gl_core
    participant VK as vk_*
    App->>GL: sn_gl_init
    GL->>VK: window, instance, surface, device, swapchain, pipeline, command buffers, sync
    loop each frame
        App->>App: sn_pal_pollEvents
        App->>GL: sn_gl_renderOneFrame
        GL->>VK: wait fence, acquire, record, submit, present
    end
    App->>GL: sn_gl_shutDown
    GL->>VK: vkDeviceWaitIdle, destroy in reverse order
```

## Usage

From `examples/ex_gl_triangle.c` (`build/examples/ex_gl_triangle`):

```c
sn_pal_init(&(snPALInitParams){.core_allocator = a, .gfx_allocator = a});
sn_gl_init(&(snGLInitParams){.allocator = a});

snPALEvent ev;
for (;;) {
    sn_pal_pollEvents(&ev);
    if (ev == SN_PAL_EVT_QUIT) break;
    sn_gl_renderOneFrame();
}

sn_gl_shutDown();
sn_pal_shutDown();
```

Note: the main `santeria` executable does not start the renderer yet (`sn_fe_init` has a `FIXME: init renderer`; see [Frontend](../Frontend.md)).

## Vulkan mental model

![Vulkan Diagram](../images/vulkan-diagram.webp)

Source: https://www.reddit.com/r/vulkan/comments/he1oo0/simple_vulkan_mental_model/
