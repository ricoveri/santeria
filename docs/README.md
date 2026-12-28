# Santería engine documentation

Reference documentation for the Santería game engine (C17, clang, Linux/Windows): what each component does, how it is implemented, and its type and function reference. Pages describe the code as it is today; the code is the source of truth. Each page ends its sections with the files it covers.

## Module map

| Page | Module | Headers (`include/santeria/`) |
|------|--------|-------------------------------|
| [Building](Building.md) | Toolchain, presets, options, tests, conventions | – |
| [Frontend](Frontend.md) | `sn_fe_main`, init/run/shutdown order, entry points | `frontend.h` |
| [Core](Core.md) | Types, limits, prerequisites, errors, logging, file reading | `types.h`, `limits.h`, `prereqs.h`, `error.h`, `log.h`, `file.h` |
| [Memory](Memory.md) | Allocator handles | `memory/memory.h` |
| [Collections](Collections.md) | Queue, list, hash map | `collection/cl_*.h` |
| [CVars](CVars.md) | Config variables, CLI args, TOML config | `cvar/*.h` |
| [Scene](Scene.md) | Scenes, scene objects, lifecycle | `scene.h` |
| [Math](Math.md) | Scalar macros, prime search, vectors, color, 4x4 matrices and camera transforms | `math/*.h` |
| [PAL](pal/README.md) | Platform layer on SDL3: init, events | `pal/pal_core.h` |
| ↳ [gfx](pal/gfx.md) | Window and Vulkan surface glue | `pal/pal_gfx.h` |
| ↳ [input](pal/input.md) | Action-based keyboard input | `pal/pal_input.h` |
| ↳ [thread](pal/thread.md) | Mutex, worker pool | `pal/pal_thread.h` |
| ↳ [job](pal/job.md) | Job queue | `pal/pal_job.h` |
| ↳ [cpu-time](pal/cpu-time.md) | Core count, clocks | `pal/pal_cpu.h`, `pal/pal_time.h` |
| [GL](gl/README.md) | Vulkan renderer: public API and architecture | `gl/gl_core.h` |
| ↳ [transforms](gl/transforms.md) | Coordinate systems, model/view/projection, winding | `math/math_matrix.h`, `gl/gl_core.h` |
| ↳ [instance](gl/vulkan/instance.md) | Bootstrap, instance, layers, extensions, debug, surface | internal |
| ↳ [devices](gl/vulkan/devices.md) | GPU selection, logical device, queues | internal |
| ↳ [swapchain](gl/vulkan/swapchain.md) | Swapchain and recreation | internal |
| ↳ [pipeline](gl/vulkan/pipeline.md) | Render pass, pipeline, shaders | internal |
| ↳ [draw](gl/vulkan/draw.md) | Commands, sync, per-frame loop | internal |

## Tutorials

Step-by-step guides to the GL API, for readers new to 3D graphics: see [tutorials](tutorials/README.md).

1. [Drawing polygons: a triangle](tutorials/gl-01-triangle.md)
2. [The coordinate system](tutorials/gl-02-coordinates.md)
3. [Transforming meshes](tutorials/gl-03-transforms.md)
4. [The camera](tutorials/gl-04-camera.md)

## Dependencies between modules

```mermaid
flowchart BT
    core[Core: types, error, log, file]
    mem[Memory]
    cl[Collections]
    math[Math]
    cvar[CVars]
    pal[PAL]
    gl[GL]
    scene[Scene]
    fe[Frontend]
    mem --> core
    cl --> mem
    cl --> math
    cvar --> cl
    cvar --> mem
    pal --> cl
    pal --> mem
    gl --> pal
    gl --> mem
    scene --> cl
    scene --> mem
    scene --> math
    scene --> gl
    fe --> scene
    fe --> cvar
    fe --> pal
    fe --> mem
```

(Arrows point from a module to what it uses. The frontend does not use GL yet.)

## Conventions used in these pages

- Function names are `sn_<module>_camelCase`; types `snPascalCase`; macros `SN_UPPER_SNAKE` (details in [Building](Building.md#coding-conventions)).
- "Asserts X" means an `SN_ASSERT`, which is compiled out in release builds. Violating it there is undefined behavior, not an error return.
- "Known limitations" sections record real behavior that is easy to trip over (leaks, missing checks, quirks); they describe the code, not intentions.
- Legacy "Aperture" `ap`/`AP_` identifiers are documented as they exist.

## Keeping these pages current

Edit the page of every module whose public API or behavior you change, in the same change as the code.
