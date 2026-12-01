# Platform Abstraction Layer (PAL)

The PAL is the only part of the engine that talks to the operating system. It is implemented on **SDL3** and covers windowing, events, input, threads, jobs, CPU info and time. Engine code above it (renderer, frontend) includes PAL headers, never SDL, with the exception of `src/pal/pal_internal.h` and `src/pal/pal_vulkan.h`, which are private to `src/`.

| Page | Covers | Files |
|------|--------|-------|
| This page | init/shutdown, event polling, internals | `pal_core.h/.c`, `pal_internal.h` |
| [gfx](gfx.md) | window ("graphics context"), Vulkan surface glue | `pal_gfx.*`, `pal_vulkan.*` |
| [input](input.md) | action-based keyboard input | `pal_input.*` |
| [thread](thread.md) | mutex, worker thread pool | `pal_thread.*` |
| [job](job.md) | job queue on top of the pool | `pal_job.*` |
| [cpu-time](cpu-time.md) | core count, clocks | `pal_cpu.*`, `pal_time.*` |

Public headers live in `include/santeria/pal/`, sources in `src/pal/`.

## Core (`pal_core.h`, `pal_core.c`)

### Init and shutdown

```c
typedef struct snPALInitParams {
    snMemoryAllocator *core_allocator;  // PAL-wide allocator (required)
    snMemoryAllocator *gfx_allocator;   // allocator for graphics contexts (required)
} snPALInitParams;

snError sn_pal_init(snPALInitParams *params);
snBool  sn_pal_wasInit(void);
void    sn_pal_shutDown(void);
```

`sn_pal_init`:
1. Asserts params, both allocators, and that PAL is not already initialized.
2. `SDL_Init(SDL_INIT_EVENTS | SDL_INIT_VIDEO)`. Failure returns `SN_ERR_PAL_INIT` with the SDL error text.
3. Sets the init flag, stores `core_allocator`, hands `gfx_allocator` to the graphics module (`sn_gfx_setMemoryAllocator`).

`sn_pal_shutDown` calls `SDL_Quit()` if any SDL subsystem is up, clears the three event callbacks, the allocator and the init flag. Safe to call even if init failed. Shut down PAL **after** everything that depends on it (jobs, input, renderer).

Nearly every other PAL function asserts `sn_pal_wasInit()`; these assertions vanish in release builds.

### Event polling

```c
typedef enum {
    SN_PAL_EVT_NONE = 0,
    SN_PAL_EVT_QUIT,
    SN_PAL_EVT_INPUT,
    SN_PAL_EVT_GFX_CTX_RESIZE,
    SN_PAL_EVT_GFX_CTX_MINIMIZE,
    SN_PAL_EVT_GFX_CTX_MAXIMIZE,
} snPALEvent;

void sn_pal_pollEvents(snPALEvent *event);
```

`sn_pal_pollEvents` drains SDL's queue until it finds an event it cares about, then **returns that single event** in `*event`. Unrecognised SDL events are discarded. If nothing relevant is pending, `*event` is `SN_PAL_EVT_NONE`. Because only one relevant event is returned per call, callers must call it in a loop until `SN_PAL_EVT_NONE`.

| SDL event | `*event` | Callback invoked first |
|-----------|----------|------------------------|
| `SDL_EVENT_QUIT` | `SN_PAL_EVT_QUIT` | – |
| `SDL_EVENT_KEY_DOWN` / `KEY_UP` | `SN_PAL_EVT_INPUT` | input callback (`const SDL_Event *`) |
| `SDL_EVENT_WINDOW_RESIZED` / `WINDOW_MAXIMIZED` | `SN_PAL_EVT_GFX_CTX_RESIZE` | resize callback `void (*)(void)` |
| `SDL_EVENT_WINDOW_MINIMIZED` | `SN_PAL_EVT_GFX_CTX_MINIMIZE` | minimize callback with `true` |
| `SDL_EVENT_WINDOW_RESTORED` | `SN_PAL_EVT_GFX_CTX_MAXIMIZE` | minimize callback with `false` |

Note that "restored" is reported as `..._MAXIMIZE`. Mouse, gamepad, text-input and other window events are currently ignored. Asserts that PAL is initialized.

### Internal callback registration (`pal_internal.h`)

Private to `src/`. The engine layers register themselves instead of the PAL knowing about them:

| Function | Registered by |
|----------|---------------|
| `sn_pal_setInputEventsCallback(void (*)(const SDL_Event *))` | `sn_input_init` ([input](input.md)) |
| `sn_pal_setWindowResizeEventCallback(void (*)(void))` | renderer (swapchain recreation, see [GL](../gl/README.md)) |
| `sn_pal_setWindowMinimizeEventCallback(void (*)(snBool))` | renderer (pause rendering while minimized) |
| `sn_gfx_setMemoryAllocator(snMemoryAllocator *)` | `sn_pal_init` |

There is one slot per callback. Callbacks run on the thread that calls `sn_pal_pollEvents` (the main thread).

## Allocators

| Allocator | Used for |
|-----------|----------|
| `core_allocator` | Stored by PAL core; asserted non-NULL when polling |
| `gfx_allocator` | `snPALGraphicsContext` allocation |
| input allocator | Passed to `sn_input_init` |
| `job_malloc`, `threadpool_malloc` | Passed to `sn_job_init` |

The frontend creates a separate STDC allocator for each (see [Frontend](../Frontend.md)).

## Platform notes

- Linux and Windows only; macOS is rejected at configure time.
- Window flags depend on the CMake option `SANTERIA_PAL_ENABLE_WINDOW_RESIZE` (see [gfx](gfx.md)).
- On Wayland a window is only mapped after a frame is presented; see `sn_gfx_contextPresentSolid`.
