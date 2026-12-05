# Vulkan: core, instance, layers, extensions, debug, surface

Everything needed before a device exists: the bootstrap/teardown sequence (`vk_core`), instance creation, validation layers, extensions, the debug messenger and the window surface.

| File (under `src/gl/vk/`) | Role |
|---------------------------|------|
| `vk_core.{h,c}` | `sn_vk_init` / `sn_vk_shutDown`: orchestrates all Vulkan submodules, owns `VkInstance` |
| `vk_layers.{h,c}` | Validation-layer selection |
| `vk_extensions.{h,c}` | Instance extension list |
| `vk_debug.{h,c}` | `VK_EXT_debug_utils` messenger |
| `vk_window_surface.{h,c}` | `VkSurfaceKHR` owner |

All are internal to the renderer (included as `gl/vk/...`); only `gl_core.h` is public. See [GL overview](../README.md) for context.

## Submodule pattern

Every submodule keeps its state in file-static globals (`g_vk_<name>_*`), takes its allocator in an `sn_vk_<name>_init(allocator)` call, is torn down by `sn_vk_<name>_shutDown(...)`, and asserts its init flag in each function. State is therefore singleton: **one renderer, one device, one swapchain**. Submodules tolerate shutdown after a partial init, which is what makes `sn_vk_shutDown` safe on early failure.

## Core (`vk_core`)

```c
typedef struct snVkInitParams {
    snMemoryAllocator *ext_allocator;
    snMemoryAllocator *dev_allocator;
    snMemoryAllocator *swap_allocator;
    snMemoryAllocator *pipeline_allocator;
    snMemoryAllocator *shader_allocator;
    snMemoryAllocator *command_allocator;
    snPALGraphicsContext *gfx_ctx;          // window created by gl_core
} snVkInitParams;

snError sn_vk_init(snVkInitParams *params);
void    sn_vk_shutDown(void);
```

`sn_gl_init` passes the same allocator for every field (marked `FIXME` to split per submodule for leak tracking). All fields are asserted.

### `sn_vk_init` sequence

1. **Bootstrap submodules** (allocators and flags only, no Vulkan objects): window surface → extensions → devices → swapchain → pipeline → shader → command → draw (`sn_vk_draw_init` also registers the PAL resize/minimize callbacks).
2. Create `VkInstance`.
3. Debug messenger (debug builds only).
4. Window surface (via PAL).
5. Pick physical device ([devices](devices.md)).
6. Create logical device.
7. Create swapchain ([swapchain](swapchain.md)).
8. Create image views; choose the depth format and create the depth image ([swapchain](swapchain.md#depth-image)).
9. Create graphics pipeline and render pass with the depth format ([pipeline](pipeline.md)).
10. Create framebuffers.
11. Create command pool ([draw](draw.md)).
12. Allocate command buffers.
13. Create sync primitives.

Any failure returns immediately; the caller (`sn_gl_init` → frontend) is expected to call `sn_vk_shutDown`, which destroys whatever exists.

### `sn_vk_shutDown` order

`vkDeviceWaitIdle` (if a device exists, via `sn_vk_dev_peekLogicalDevice`) → draw → command → shader → pipeline → swapchain → device → extensions → window surface → debug messenger → `vkDestroyInstance`. The surface and debug messenger are destroyed while the instance is still alive; the native window is destroyed afterwards by `sn_gl_shutDown`.

### Instance creation

`sn_vk_createInstance` (static):
- `VkApplicationInfo`: name/engine `"Santería"`, versions `1.0.0` (all `FIXME`: hard-coded), `apiVersion = VK_API_VERSION_1_0`.
- Layers: in debug builds, `sn_vk_layer_getEnabledLayers`; in release none.
- Extensions: `sn_vk_ext_getEnabledExtensions`.
- In debug builds a `VkDebugUtilsMessengerCreateInfoEXT` is chained through `pNext` so instance create/destroy are also covered by validation.
- Error: `SN_ERR_VK_INSTANCE_CREATE` with `string_VkResult`.

## Layers (`vk_layers`)

```c
#define SN_VK_ENABLE_VALIDATION_LAYERS  // true if SN_CONFIG_DEBUG, else false

snError sn_vk_layer_getEnabledLayers(const char *const **layers, snUInt32 *layerCount);
```

Requests `VK_LAYER_KHRONOS_validation`. It enumerates instance layers (debug builds log all of them) and returns `SN_ERR_VK_VALIDATION_LAYERS_UNAVAILABLE` if the layer is missing, so debug builds **fail to start** when the Vulkan validation layers are not installed. The returned array is static.

## Extensions (`vk_extensions`)

```c
snError sn_vk_ext_init(snMemoryAllocator *allocator);
void    sn_vk_ext_shutDown(void);
snError sn_vk_ext_getEnabledExtensions(const char *const **names, snUInt32 *count);
```

- Required extensions come from SDL via `sn_pal_VkGetRequiredInstanceExt` ([PAL gfx](../../pal/gfx.md)).
- Debug builds append `VK_EXT_DEBUG_UTILS_EXTENSION_NAME`: a heap array (`count + 1` pointers) from the extension allocator, freed in `shutDown`. Release builds return SDL's array unchanged.
- The result is logged at debug level. Do not free the returned pointers.

## Debug messenger (`vk_debug`)

```c
void    sn_vk_debug_populateMessengerCreateInfo(VkDebugUtilsMessengerCreateInfoEXT *createInfo);
snError sn_vk_debug_createMessenger(VkInstance *instance);
void    sn_vk_debug_destroyMessenger(VkInstance instance);
```

- Severities: verbose, warning, error. Types: general, validation, performance.
- The callback (`sn_vk_debug_callback`) always returns `VK_FALSE` (never aborts the call). For severity ≥ warning it logs through `SN_LOG_DEBUG`: `validation layer: [<type>]: <message>`. These messages are therefore only visible in debug builds, at debug log level, and are not routed to `WARN`/`ERROR`.
- `createMessenger` loads `vkCreateDebugUtilsMessengerEXT` with `vkGetInstanceProcAddr`. Error: `SN_ERR_VK_DEBUG_MESSENGER`.
- `destroyMessenger` is a no-op if the messenger or instance is null; if the destroy function pointer is missing it logs a warning.

## Window surface (`vk_window_surface`)

```c
void         sn_vk_wsurf_init(void);
snError      sn_vk_wsurf_createWindowSurface(snPALGraphicsContext *ctx, VkInstance instance);
VkSurfaceKHR sn_vk_wsurf_getSurface(void);
void         sn_vk_wsurf_shutDown(VkInstance instance);
```

Thin owner of the single `VkSurfaceKHR` created through `sn_pal_VkCreateSurface`. `getSurface` asserts the surface exists. `shutDown` calls `vkDestroySurfaceKHR` (if non-null) and clears the flag.
