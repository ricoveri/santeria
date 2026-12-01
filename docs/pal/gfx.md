# PAL: graphics context and Vulkan glue

Window creation on top of SDL3, plus the two SDL calls the renderer needs to reach Vulkan.

| File | Role |
|------|------|
| `include/santeria/pal/pal_gfx.h`, `src/pal/pal_gfx.c` | Public: window ("graphics context") lifecycle |
| `src/pal/pal_vulkan.h`, `src/pal/pal_vulkan.c` | Internal: Vulkan instance extensions + surface (used by `src/gl/vk/`) |
| `src/pal/pal_internal.h` | Internal: context struct definition, allocator and callback setters |

Requires [PAL init](README.md) first (`SN_ASSERT(sn_pal_wasInit())` in every call).

## Concepts

A **graphics context** is one SDL window. It is created hidden, shown explicitly, and optionally flagged for Vulkan. The renderer ([GL](../gl/README.md)) takes a context and builds its surface on it.

```c
typedef struct snPALGraphicsContext { SDL_Window *window; } snPALGraphicsContext;  // pal_internal.h
```

The type is opaque to the public headers (forward-declared in `prereqs.h`).

## Implementation

- Window flags: `SDL_WINDOW_HIDDEN`, plus `SDL_WINDOW_VULKAN` when `enable_gl`, plus `SDL_WINDOW_RESIZABLE` when the build option `SANTERIA_PAL_ENABLE_WINDOW_RESIZE` is on (off by default: windows are fixed-size).
- The context struct is allocated from the **graphics allocator** (`snPALInitParams.gfx_allocator`, stored in a file-static by `sn_gfx_setMemoryAllocator`, called by `sn_pal_init`).
- `sn_gfx_contextDestroy` destroys the window, frees the context **and resets the allocator pointer to `NULL`**. A second context cannot be created afterward without re-running `sn_pal_init`. In practice the engine uses a single context.
- `sn_gfx_contextGetSize` reports the size in **pixels** (`SDL_GetWindowSizeInPixels`), which can differ from the requested logical size on high-DPI displays.
- `sn_gfx_contextPresentSolid` exists because on Wayland a window is not mapped until a frame is presented. It uses SDL's software window surface, which SDL refuses for Vulkan windows, hence it only works when `enable_gl == false`.

## API reference

```c
typedef struct {
    snUInt16 width;
    snUInt16 height;
    const char *title;
    snBool enable_gl;   // true: window is Vulkan-capable; PresentSolid then fails
} snPALGraphicsContextNewParams;
```

```c
snError sn_gfx_contextNew(snPALGraphicsContext **ctx, snPALGraphicsContextNewParams *opts);
```
Creates a hidden window. `*ctx` is `NULL` on failure. Error: `SN_ERR_PAL_GFX_CTX_NEW` (allocation or `SDL_CreateWindow` failure). Asserts PAL initialized and a graphics allocator set.

```c
void sn_gfx_contextDestroy(snPALGraphicsContext *ctx);
```
Destroys window and context (accepts `NULL`). See allocator note above.

```c
snError sn_gfx_contextShow(snPALGraphicsContext *ctx);
```
`SDL_ShowWindow`. Error: `SN_ERR_PAL_GFX_CTX_SHOW`.

```c
snError sn_gfx_contextPresentSolid(snPALGraphicsContext *ctx, snUInt8 red, snUInt8 green, snUInt8 blue);
```
Fills the window surface with a colour and presents. Error: `SN_ERR_PAL_GFX_CTX_PRESENT`.

```c
snError sn_gfx_contextGetSize(snPALGraphicsContext *ctx, snInt32 *width, snInt32 *height);
```
Error: `SN_ERR_PAL_GFX_GET_CTX_SIZE`.

### Internal: Vulkan glue (`pal_vulkan.h`)

```c
snError sn_pal_VkGetRequiredInstanceExt(const char *const **extensions, snUInt32 *count);
```
Wraps `SDL_Vulkan_GetInstanceExtensions`. The returned array is owned by SDL; do not free. Error: `SN_ERR_PAL_GFX_GET_VK_INST_EXT`.

```c
snError sn_pal_VkCreateSurface(snPALGraphicsContext *ctx, VkInstance instance, VkSurfaceKHR *surface);
```
Wraps `SDL_Vulkan_CreateSurface`. The caller destroys the surface with `vkDestroySurfaceKHR`. Error: `SN_ERR_PAL_GFX_CREATE_VK_SURFACE`.

### Internal: callbacks and allocator (`pal_internal.h`)

```c
void sn_gfx_setMemoryAllocator(snMemoryAllocator *allocator);
void sn_pal_setInputEventsCallback(void (*callback)(const SDL_Event *evt));
void sn_pal_setWindowResizeEventCallback(void (*callback)(void));
void sn_pal_setWindowMinimizeEventCallback(void (*callback)(snBool minimized));
```
Callbacks are invoked from `sn_pal_pollEvents`; see [PAL overview](README.md#event-polling).

## Usage

From `examples/ex_pal_window.c` / `ex_gl_triangle.c`, roughly:

```c
snPALGraphicsContext *ctx;
sn_gfx_contextNew(&ctx, &(snPALGraphicsContextNewParams){
    .width = 800, .height = 600, .title = "demo", .enable_gl = true});
sn_gfx_contextShow(ctx);
/* ... render ... */
sn_gfx_contextDestroy(ctx);
```
