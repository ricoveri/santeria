## Setup

## Requirements

- cmake
- vcpkg (bundled)

### Install dependencies

See: https://www.spinicist.org.uk/posts/vcpkg-part1/

#### Bootstrap `vcpkg`

```powershell
cd .\vcpkg\
.\bootstrap-vcpkg.bat
cd ..
```

that's it: `vcpkg` is ready to go!

#### About `CMake`

building is easy now:

```
cd aperture
cmake -S . --preset <preset>
```

currently there are four built-in cmake presets:

- `linux-debug`
- `linux-release`
- `windows-vscode-debug`
- `windows-vscode-release`

Unfortunately, there's no easy way to simply run cmake on Windows,
since that would require a portable preset that can pick up build tools
et al.. This magic is currently provided by VScode, hence why these presets work.

##### Options available in CMake

- Only available on `linux`
  - `clang` sanitizers `AddressSanitizer` and `ThreadSanitizer` via `APERTURE_SANITIZER_ADDRESS` and `APERTURE_SANITIZER_THREAD` respectively.

## About Vulkan

- Setting up `vulkan` via `vcpkg` was a pain. Therefore, I'm embracing
  using the Vulkan SDK straight from LunarG, as it worked out of the box.
  - Note to self: add [Vulkan SDK](https://vulkan.lunarg.com/sdk/home#windows) as a requirement for building this project.

# Coding conventions

## Functions

```c
apResult ap_mem_alloc(apMemoryAllocator *allocator, size_t bytes, void **buff);
apResult ap_pal_gfxCtxNew(apGfxCtx *ctx) {
  // ...
}
```

## Variables

```c
apInt8 i; // an integer example

// an example struct
typedef struct ap_data {
  apUint32 i;
  apVoid *buff;
} apData;
```

## Constants, enums and macros

```c

// example define
#define AP_PI 3.14f

// an example macro
#define AP_PUTS(s) puts(s)

// an example enum
typedef enum ap_daysoftheweek {
  AP_MONDAY,
  AP_TUESDAY,
  AP_WEDNESDAY;
  // ...
} apWeekDay;
```

# Roadmap

## TODOs

## Milestone #1 - Display a window

### Dependencies

Status: `done`

- Graphics context API
  - PAL (Platform Abstraction Layer) API foundation
    - Integration with SDL

## Milestone #3 - Multi-threading framework

### Dependencies

Status: `done`

- Worker/Job multi-threading abstraction [x]
  - Migrate to SDL3 [x]
  - config.h.in [x]
  - Queue container [x]
    - Standard memory allocator [x]
      - Have a `ap_pal_mem_zero` macro [x]
- Log interface [x]
  - `log_debug`, `log_info`, `log_warn`, `log_error` [x]
    - `log_msg(func, line, fmt, ...)` [x]

## Milestone #2 - Vulkan-based renderer foundation

Status: `done`

### Dependencies

- Ability to draw a triangle [x]

  - `ap_gl_drawTriangle`
    - `apVec3{x,y,z}`
    - `ap_gl_renderOneFrame` [x]
      - Vulkan setup:
        - Create a VkInstance [x]
          - Establish validation layers [x]
        - Select a supported graphics card (VkPhysicalDevice) [x]
        - Create a VkDevice and VkQueue for drawing and presentation [x]
        - Create a window, window surface and swap chain [x]
        - Wrap the swap chain images into VkImageView [x]
        - Create a render pass that specifies the render targets and usage [x]
        - Create framebuffers for the render pass [x]
        - Set up the graphics pipeline [x]
        - Allocate and record a command buffer with the draw commands for every possible swap chain image [x]
        - Draw frames by acquiring images, submitting the right draw command buffer and returning the images back to the swap chain [x]
  - Render API foundation
    - `ap_gl_init` [x]
    - `ap_gl_shutDown` [x]
  - Vulkan renderer foundation (setup) [x]
    - Set up SDL and make sure it's vulkan-ready [x]

- engine foundation [x]
  - `cpu` subsystem as part of PAL [x]
    - `ap_cpu_getCoreCount()` [x]
  - `apHashMap` -> hash map implementation (base data struct needed for the config subsys) [x]
    - engine configuration: support for configuration via cvars [x]
      - engine foundation []
        - `int aperture_main(int argc, char **argv);` [x]
          - `ap_engine_init()` [x]
            - Init configuration (cvars) `opts = ap_config_init(argc, argv)` [x]
            - Initialize PAL [x]
            - Initialize job system and workers [x]
          - `ap_engine_enterGameLoop()` [x]
            - Queue main jobs [x]
            - `ap_job_start()` -> start pumping jobs. Not implemented, `ap_job_schedule` implicitely starts its ... remove that behaviour [x]
            - `while(condition);` main thread game loop
            - `ap_job_join()` [x]
          - `ap_engine_shutDown()` [x]
            - Shut down job system and workers -> `ap_job_shutDown` [x]
            - Shutdown PAL -> `ap_pal_shutDown()` [x]
            - Shutdown config subsys [x]

# Milestone #4: Input system foundation

Status: `done`

# Log

- Implement log drivers [CANCELLED]
  - REASON: using a list-based approach introduced weirdness when used from threads, I'll have to think of something different
  - One for stdout/stderr [CANCELLED]
  - One for a file [CANCELLED]

## Refactors

- Tidy up renderer source files [x]
  - Tidy up all header includes [x]
    - Investigate how to best organize headers in C [x]
      - Reorganize them so that source files have as little indirection as possible [x]
        - Include all predeclarations in `prereqs.h`
          - `prereqs.` is the only file that has to be _directly_ included in every translation unit
          - Inclusion have to be direct, that is: any symbol not recognized within the domain of a translation must have been defined in a direct inclusion and not indirectly via another header [x]
- Rename all globals to be named like g\_\* [x]
- [`vk`] Refactor: `vk_drawOneFrame` to be on its own source file at `src/gl/vk/vk_draw.c` [x]
- [`vk`] Refactor: move swapchain framebuffers from `vk_pipeline.c/h` to `vk_swapchain.c/h` [x]

## Renderer

- Improvements [x]
  - Compile pipeline shaders from strings rather than files upon startup [x]
- New features [x]
  - Support for [frames in flight](https://vulkan-tutorial.com/Drawing_a_triangle/Drawing/Frames_in_flight) [x]
  - Support for [swapchain recreation](https://vulkan-tutorial.com/Drawing_a_triangle/Swap_chain_recreation) [x]

## Input

- Input subsystem foundation [x]
  - Support for input _actions_ [x]
    - keyboard events [x]

## Development environment

- Make sure we can measure aperture is thread-safe and leak-free [x]
  - Implement ThreadSanitizer (`-fsanitize=thread` from `clang`) builds [x]
  - Implement AddressSanitizer (`-fsanitize=address` from `clang`) builds [x]
  - cmake: enforce platform detection and architecture via CMake and not via headers (prereqs.h) [x]
  - cmake:only 64-bit binaries can be done ... enforce that [x]

# Milestone #5: go open source! []

## Input system []

- mouse support []

## Refactors []

- Rebrand the whole to Santeria [x]
- Make sure all tests pass [x]
- Make sure no warnings are thrown out by clang [x]
- Proper LICENSE file []
- Initial README file []

## Linux [x]

- Make a linux binary happen [x]

  - Does it compile? [x]
    - Correct compile errors [x]
      - Set up VSCode on the Linux VM [x]
  - Do all the tests pass? [x]
  - Do all the examples run? [x]
  - Polishing the CMake environment and reduce all the pain points [x]

    - Automating requirements [x]

      - Setting up Vagrant on Windows machine [x]

        - Make a vagrant-based build-from-scratch automation [x]
        - Installing the environment
          ```sh
          apt install clang build-essential automake autoconf ninja cmake cmake-gui
          ```
        - Having CC set to `/usr/bin/clang`
        - Having `CMAKE_TOOLCHAIN_FILE` pre-set to the one located at `vcpkg`
          - `CMakePresets.json` ?
        - Dependencies installed

        ```sh
        apt install python3-jinja2

        # Dependencies for SDL3
        apt install libwayland-dev libxkbcommon-dev libegl1-mesa-dev libibus-1.0-dev libxext-dev

        # Having Vulkan SDK installed
        # Follow instruction for adding repo at: https://vulkan.lunarg.com/sdk/home#linux
        apt install vulkan-sdk
        ```

## Renderer []

- Implement initial Vertex buffers []

## Documentation

- Implement a proper `README.md` file []

# Milestone #6: ???

## Input []

- gamepad support []

### Renderer API foundation []

- Implement main API calls []
  - Investigate the main paradigm by which the API is to be used in the engine []
    - Investigate how it's done in DOOM3/quake3
    - Use the blue book
