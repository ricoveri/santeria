# Santería

A game engine written in C17. Window and input via SDL3, Vulkan renderer,
job/thread system, collections and a cvar config system.

Roadmap and milestone status: [ROADMAP.md](ROADMAP.md). Module design notes:
[docs/](docs/).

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
