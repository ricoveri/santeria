# Santería

A game engine written in C17. Window and input via SDL3, Vulkan renderer,
job/thread system, collections and a cvar config system.

> [!WARNING]
> **Santería is in a very immature, early-stage state. It is not usable for
> making games yet.**
>
> - APIs, headers and behavior change without notice and without any
>   stability or compatibility guarantee.
> - The renderer draws one hard-coded triangle. There are no vertex buffers,
>   textures, materials or scene API.
> - The `santeria` executable does not open a window yet; only the examples
>   (e.g. `ex_gl_triangle`) exercise the renderer.
> - Input is keyboard only (no mouse or gamepad).
> - Known bugs exist and are tracked as
>   [GitHub issues](https://github.com/ricoveri/santeria/issues).
>
> Expect rough edges, missing features and breaking changes. Treat it as a
> learning and experimentation project for now.

Detailed reference documentation: [docs/](docs/README.md).

## Requirements

- **clang >= 18.1** (other compilers are rejected at configure time)
- **64-bit only**; **Linux and Windows only** (macOS is rejected)
- CMake >= 3.25, Ninja, Python 3 (shader header generation)
- [SDL3](https://libsdl.org) built with Vulkan support, installed system-wide
- [xxHash](https://xxhash.com), installed system-wide
- Vulkan SDK (headers, loader, and `shaderc_combined`), installed system-wide.
  Also needs `vk_enum_string_helper.h` (Vulkan Utility Libraries; bundled with
  the LunarG SDK, a separate package on Arch)
- Vulkan validation layers (`VK_LAYER_KHRONOS_validation`), for debug builds
  only. Bundled with the LunarG SDK; a separate package on Arch. Without
  them, debug builds fail at startup with
  `SN_ERR_VK_VALIDATION_LAYERS_UNAVAILABLE`

SDL3 and xxHash must be discoverable via `find_package(... CONFIG)`.

### Linux package hints

Arch:

```sh
sudo pacman -S clang cmake ninja python sdl3 xxhash vulkan-headers vulkan-utility-libraries vulkan-icd-loader shaderc vulkan-validation-layers vulkan-tools
```

`vulkan-tools` provides `vulkaninfo`. Check the validation layer is visible
with:

```sh
vulkaninfo --summary
vulkaninfo | grep VK_LAYER_KHRONOS_validation
```

Ubuntu: see the [Vagrantfile](Vagrantfile) for the full, tested package list
(LLVM 18 from apt.llvm.org, LunarG Vulkan SDK, SDL3 build dependencies).

## Build

Configuration is driven by CMake presets in `CMakePresets.json`. List them with:

```sh
cmake --list-presets
```

### Presets

| Preset                  | Platform | Build type | Notes                                                        |
| ----------------------- | -------- | ---------- | ------------------------------------------------------------ |
| `linux-debug`           | Linux    | Debug      | Uses `/usr/bin/clang`. Builds into `build/`.                 |
| `linux-release`         | Linux    | Release    | Uses `/usr/bin/clang`. Builds into `build/`.                 |
| `linux-vagrant-debug`   | Linux VM | Debug      | Hard-coded `/home/vagrant` paths and LLVM 18. Vagrant only.  |
| `windows-vscode-debug`  | Windows  | Debug      | Needs a shell with the MSVC/clang toolchain env (see below). |
| `windows-vscode-release`| Windows  | Release    | Same as above.                                               |

All presets use the Ninja generator.

### Linux

```sh
cmake --preset linux-debug      # or linux-release
cmake --build build
ctest --test-dir build --output-on-failure
```

Run:

```sh
build/santeria                  # engine
build/examples/ex_gl_triangle   # examples are ex_<name>
```

### Windows

There is no portable preset: the build tools must be on `PATH`. The
`windows-vscode-*` presets work from a VS Code terminal that has the
toolchain environment loaded (or any Developer shell that provides `clang`
and `ninja`).

```sh
cmake --preset windows-vscode-debug   # or windows-vscode-release
cmake --build build
ctest --test-dir build --output-on-failure
```

### Vagrant (Ubuntu VM)

Builds and tests from scratch inside an Ubuntu 22.04 VM:

```sh
vagrant up
```

This provisions the toolchain and dependencies, then configures with
`linux-vagrant-debug` into `/home/vagrant/build`.

## CMake options

Pass with `-D<NAME>=ON` at configure time, e.g.
`cmake --preset linux-debug -DSANTERIA_CLANG_ENABLE_SANITIZER_ADDRESS=ON`.

| Option                                     | Description                                    |
| ------------------------------------------ | ---------------------------------------------- |
| `SANTERIA_CLANG_ENABLE_SANITIZER_ADDRESS`  | AddressSanitizer (Linux). Don't combine.       |
| `SANTERIA_CLANG_ENABLE_SANITIZER_THREAD`   | ThreadSanitizer (Linux). Don't combine.        |
| `SANTERIA_PAL_ENABLE_WINDOW_RESIZE`        | Allow window resizing.                         |

## Notes

- Builds use `-Wall -Wextra -Werror`; any warning breaks the build.
- Re-run the configure step after adding or removing a `.c` file (sources are globbed).
- `include/santeria/config.h` and `src/gl/vk/shaders/vk_shader_*.h` are generated; never edit them.

## Documentation

Reference documentation lives in [docs/](docs/README.md): what each module does,
how it is implemented, and its type and function reference.

| Page | Covers |
| ---- | ------ |
| [docs/README.md](docs/README.md) | Index, module map, dependency diagram |
| [docs/Building.md](docs/Building.md) | Toolchain, presets, options, tests, conventions |
| [docs/Frontend.md](docs/Frontend.md) | Startup, run loop and shutdown order |
| [docs/Core.md](docs/Core.md) | Types, limits, errors, logging, file reading |
| [docs/Memory.md](docs/Memory.md) | Allocators |
| [docs/Collections.md](docs/Collections.md) | Queue, list, hash map |
| [docs/CVars.md](docs/CVars.md) | Config variables, CLI args, TOML config |
| [docs/Math.md](docs/Math.md) | Math helpers and vector types |
| [docs/pal/](docs/pal/README.md) | Platform layer: window, input, threads, jobs |
| [docs/gl/](docs/gl/README.md) | Vulkan renderer and its internals |

## License

Santería is released under the zlib license (see [LICENSE](LICENSE)).

    Santería - A game engine in C
    Copyright (c) 2024+ Alejandro Ricoveri

    This software is provided 'as-is', without any express or implied
    warranty. In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
       claim that you wrote the original software. If you use this software
       in a product, an acknowledgment in the product documentation would be
       appreciated but is not required.
    2. Altered source versions must be plainly marked as such, and must not be
       misrepresented as being the original software.
    3. This notice may not be removed or altered from any source distribution.
