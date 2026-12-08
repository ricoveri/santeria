# Graphics Library (GL, the renderer)

A Vulkan renderer. Its public surface is `santeria/gl/gl_core.h` (init, shutdown, frame) and `santeria/gl/gl_mesh.h` (meshes); everything under `src/gl/` other than those headers is internal. Callers create meshes, then draw them each frame between `sn_gl_frameBegin` and `sn_gl_frameEnd`, each draw with its own model matrix. A camera is one view-projection matrix set per frame (or per pass) with `sn_gl_setViewProjection`; GL has no camera object. See [transforms](transforms.md) for the coordinate systems and how to build each matrix. One light is set per frame with `sn_gl_setLight` (see [lighting](lighting.md)). There are no textures or scene API. A depth buffer is always on (see below).

New to GL? Start with the [tutorials](../tutorials/README.md): drawing a triangle, the coordinate systems, transforms and the camera.

| Page | Covers |
|------|--------|
| This page | Public API, architecture, lifecycle |
| [transforms](transforms.md) | Coordinate systems (model, world, view, clip, NDC), building the model, view and projection matrices, winding |
| [lighting](lighting.md) | `sn_gl_setLight`: the spot light, its UBO, the shader math, per-frame semantics |
| [mesh](mesh.md) | Meshes: vertex layout, creation, upload, destruction (`gl_mesh`, `vk_buffer`) |
| [vulkan/instance](vulkan/instance.md) | `vk_core`, instance, layers, extensions, debug messenger, surface |
| [vulkan/devices](vulkan/devices.md) | Physical device selection, logical device, queues |
| [vulkan/swapchain](vulkan/swapchain.md) | Swapchain, image views, depth image, framebuffers, recreation |
| [vulkan/pipeline](vulkan/pipeline.md) | Render pass, graphics pipeline, shaders (shaderc) |
| [vulkan/uniform](vulkan/uniform.md) | Descriptor set layout, pool and sets, per-frame light UBOs (`vk_uniform`) |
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

snError sn_gl_frameBegin(void);
snError sn_gl_setViewProjection(const snMat4f *viewProj);
snError sn_gl_draw(const snGLMesh *mesh, const snMat4f *model);
snError sn_gl_frameEnd(void);
```

### `sn_gl_init`

Asserts `params`, the allocator, and `sn_pal_wasInit()`. Then:

1. Creates a PAL graphics context with `enable_gl = true` and shows it. **The window is fixed at 800×600 titled "Example Window"** (`FIXME` in `gl_core.c`). Errors are forwarded from PAL (`SN_ERR_PAL_GFX_CTX_NEW`, `SN_ERR_PAL_GFX_CTX_SHOW`).
2. Calls `sn_vk_init` with the same allocator for all six submodule slots (see [instance](vulkan/instance.md#core-vk_core) for the sequence). Vulkan errors are `SN_ERR_VK_*` ([Core](../Core.md#errors-errorh-errorc)).
3. Marks the renderer initialized. GL holds no geometry of its own: callers create [meshes](mesh.md).

On failure the caller should still call `sn_gl_shutDown`; every submodule tolerates partial initialization.

### `sn_gl_shutDown`

If a frame is still open, logs a warning and ends it with `sn_gl_frameEnd`. Then `sn_vk_shutDown()` (the Vulkan surface must be destroyed before the native window), then destroys the PAL context, then clears the allocator. Destroy every [mesh](mesh.md) before calling it: mesh buffers belong to the logical device that shutdown destroys.

### Frame submission

```c
if (sn_gl_frameBegin() == SN_OK) {
    sn_gl_setViewProjection(&viewProj);   // optional: default view otherwise
    sn_gl_setLight(&light);               // optional: no light otherwise
    sn_gl_draw(mesh, &model);             // any number of draws
    sn_gl_frameEnd();
}
```

Call once per loop iteration after `sn_pal_pollEvents`. Frame pacing comes from the swapchain present mode (mailbox if available, else FIFO/vsync). Each call reads the current handles from the device, pipeline, swapchain and surface getters (they change when the swapchain is recreated) and hands them to [vk_draw](vulkan/draw.md#frame-algorithm).

- **`sn_gl_frameBegin`** waits for the frame slot, acquires a swapchain image, begins the command buffer and the render pass, binds the pipeline and the frame slot's descriptor set, sets viewport and scissor, and resets the light to none (see `sn_gl_setLight`). On anything but `SN_OK` no frame is open: skip the draws and do **not** call `sn_gl_frameEnd`.
- **`sn_gl_setViewProjection`** sets the camera: one matrix, `proj * view`, mapping world space to clip space. Build it with `sn_math_mat4fViewProjection` ([Math](../Math.md)), which fixes the multiplication order. It is pushed once (offset 64 of the push constant block) and stays in effect for every later draw in the frame until set again, so cameras can switch between draws. Every `sn_gl_frameBegin` resets it to the **default view**, `sn_math_mat4fOrthographic(&m, -1, 1, -1, 1, -1, 1)`: no perspective, the box from -1 to 1 stretched to the window, and the same axes as any camera (+X right, +Y up, +Z towards the viewer). GL has no camera object: a camera is a pose in the world and the view matrix is its inverse, so camera objects belong above GL.
- **`sn_gl_setLight`** sets the frame's light (a spot light for now): position, direction, cone angles, range, color, intensity and an ambient term, all in world space. It copies the light into this frame slot's uniform buffer. **Unlike the camera, it is not recorded per draw**: the GPU reads the buffer when the frame runs, so the last call in a frame applies to every draw of that frame, including draws made before it. Call it once, before the draws. Every `sn_gl_frameBegin` resets it to no light (surfaces show their vertex color unchanged), so existing code renders as before. See [lighting](lighting.md).
- **`sn_gl_draw`** records the draw at once (immediate recording): `vkCmdPushConstants` with the 64-byte model matrix, bind the mesh's vertex and index buffers, `vkCmdDrawIndexed`. Draws run in call order, and there is no cap on draws per frame. The model matrix belongs to the draw, not the mesh, so one mesh can be drawn many times per frame. Overlapping draws resolve per pixel by depth (test `LESS`, cleared to the far plane each frame), so for opaque meshes draw order does not decide what shows. `ex_gl_2cubes` draws the far cube last to show it.
- **`sn_gl_frameEnd`** ends the render pass and the command buffer, submits and presents. The frame is closed even when it fails.

| Function | Result | When |
|----------|--------|------|
| `sn_gl_frameBegin` | `SN_ERR_GL_NOT_INITIALIZED` | before `sn_gl_init` |
| | `SN_ERR_GL_FRAME_ALREADY_STARTED` | a frame is already open |
| | `SN_ERR_VK_DRAW_WINDOW_MINIMIZED` | window minimized; skip the frame |
| | `SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED` | swapchain rebuilt (resize); skip the frame |
| | `SN_ERR_VK_DRAW_FRAME`, `SN_ERR_VK_COMMAND_BUFFER_REC_BEGIN` | acquire or recording failed |
| `sn_gl_setViewProjection` | `SN_ERR_GL_FRAME_NOT_STARTED` | outside `frameBegin`/`frameEnd` |
| | `SN_ERR_GL_INVALID_ARGUMENT` | `viewProj` is `NULL` |
| `sn_gl_setLight` | `SN_ERR_GL_FRAME_NOT_STARTED` | outside `frameBegin`/`frameEnd` |
| | `SN_ERR_GL_INVALID_ARGUMENT` | `light` is `NULL`, type is not spot, zero-length direction, `range <= 0`, negative intensity, or cones not `0 <= inner <= outer < pi/2` |
| `sn_gl_draw` | `SN_ERR_GL_FRAME_NOT_STARTED` | outside `frameBegin`/`frameEnd` |
| | `SN_ERR_GL_MESH_INVALID` | `mesh` or `model` is `NULL` |
| `sn_gl_frameEnd` | `SN_ERR_GL_FRAME_NOT_STARTED` | no open frame |
| | `SN_ERR_VK_COMMAND_BUFFER_REC_END`, `SN_ERR_VK_DRAW_FRAME` | recording, submit or present failed |

None of these log on their own (the acquire path logs a `WARN` when it recreates the swapchain); the message is in `sn_err_getLastError()`.

## Architecture

```mermaid
flowchart TD
    GL[gl_core.c] --> CORE[vk_core: bootstrap + instance]
    CORE --> EXT[vk_extensions / vk_layers / vk_debug]
    CORE --> SURF[vk_window_surface]
    CORE --> DEV[vk_devices]
    CORE --> SWAP[vk_swapchain]
    CORE --> PIPE[vk_pipeline + vk_shader]
    CORE --> UNI[vk_uniform]
    CORE --> CMD[vk_command]
    CORE --> DRAW[vk_draw]
    SURF -. SDL surface .-> PALV[pal_vulkan]
    EXT -. SDL extensions .-> PALV
    DEV --> SWAP
    PIPE --> SWAP
    PIPE -. set layout .-> UNI
    DRAW -. descriptor set .-> UNI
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
        App->>GL: sn_gl_frameBegin
        GL->>VK: wait fence, acquire, begin command buffer and render pass, push default viewProj
        App->>GL: sn_gl_setViewProjection (per camera)
        GL->>VK: push viewProj
        App->>GL: sn_gl_draw (per mesh)
        GL->>VK: push model matrix, bind buffers, draw indexed
        App->>GL: sn_gl_frameEnd
        GL->>VK: end pass, submit, present
    end
    App->>GL: sn_gl_shutDown
    GL->>VK: vkDeviceWaitIdle, destroy in reverse order
```

## Usage

From `examples/ex_gl_triangle.c` (`build/examples/ex_gl_triangle`):

```c
sn_pal_init(&(snPALInitParams){.core_allocator = a, .gfx_allocator = a});
sn_gl_init(&(snGLInitParams){.allocator = a});

snGLMesh *triangle = NULL;
sn_gl_meshNew(&triangle, &(snGLMeshNewParams){
    .vertices = vertices, .vertexCount = 3, .indices = indices, .indexCount = 3});

snMat4f model;
sn_math_mat4fIdentity(&model);

snPALEvent ev;
for (;;) {
    sn_pal_pollEvents(&ev);
    if (ev == SN_PAL_EVT_QUIT) break;
    if (sn_gl_frameBegin() == SN_OK) {
        sn_gl_draw(triangle, &model);
        sn_gl_frameEnd();
    }
}

sn_gl_meshDestroy(triangle);
sn_gl_shutDown();
sn_pal_shutDown();
```

Note: the main `santeria` executable does not start the renderer yet (`sn_fe_init` has a `FIXME: init renderer`; see [Frontend](../Frontend.md)).

## Vulkan mental model

![Vulkan Diagram](../images/vulkan-diagram.webp)

Source: https://www.reddit.com/r/vulkan/comments/he1oo0/simple_vulkan_mental_model/
