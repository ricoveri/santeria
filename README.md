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

`CMake` needs `CMAKE_TOOLCHAIN_FILE` variable for it to be able to work alongside `vcpkg`

example:

```
cmake -B build/ -S . -GNinja -DCMAKE_TOOLCHAIN_FILE=vcpkg/scripts/buildsystems/vcpkg.cmake
```

Anyways, I've added that variable on `.vscode/settings.json`, meaning that when I configure/build
this project, it should work "out of the box" ... not sure at this point to be honest

NOTE TO SELF: try this project in a Linux VM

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

- Have a `ap_pal_zeroMemory` macro
- Error API
  - `ap_err_set(apString *err)`
  - `apResult ap_err_get(void)`

## Milestone #1 - Display a window

### Dependencies

- Graphics context API
  - PAL (Platform Abstraction Layer) API foundation
    - Integration with SDL

## Milestone #3 - Multi-threading framework

### Dependencies

- Standard memory allocator
  - Queue container
    - Worker/Job multi-threading abstraction
- Logger

## Milestone #2 - Vulkan-based renderer foundation

### Dependencies

- Ability to draw a triangle
  - Vulkan renderer foundation (setup)
    - Set up SDL and make sure it's vulkan-ready
