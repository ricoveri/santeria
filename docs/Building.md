# Building, testing and conventions

Reference for the build system and the rules code in this repository follows. `AGENTS.md` at the repository root is the short version of the conventions section.

## Toolchain and platform

| Requirement | Enforced in |
|-------------|-------------|
| **clang ≥ 18.1** only (other compilers fail at configure time) | `cmake/compiler.cmake` |
| C17 (`CMAKE_C_STANDARD 17`, required) | `cmake/compiler.cmake` |
| **64-bit only** | `cmake/platform.cmake` |
| **Linux and Windows** (macOS is rejected) | `cmake/platform.cmake` |
| CMake ≥ 3.25, Ninja | `CMakeLists.txt`, presets |
| `python3` (`python` on Windows) for shader header generation | `src/gl/vk/shaders/CMakeLists.txt` |

System-wide dependencies (`cmake/deps.cmake`):

| Dependency | Found by | Used for |
|------------|----------|----------|
| SDL3 (with Vulkan support) | `find_package(SDL3 CONFIG)` | [PAL](pal/README.md) |
| xxHash | `find_package(xxHash CONFIG)`, falling back to pkg-config `libxxhash` | [hash map](Collections.md#hash-map) |
| Vulkan SDK incl. `shaderc_combined` | `find_package(Vulkan COMPONENTS shaderc_combined)` | [GL](gl/README.md), runtime shader compile |
| glslang, SPIRV, SPIRV-Tools(-opt) | `find_library` (non-Windows, optional) | Needed when the distro's `libshaderc_combined.a` does not bundle them (e.g. Arch); the LunarG SDK bundles them |
| `stdc++` | linked on non-Windows | `libshaderc_combined.a` is C++ |

The `Vagrantfile` provisions Ubuntu 22.04 from scratch (clang 18, CMake from Kitware, SDL3 build dependencies, LunarG Vulkan SDK) and is the reference for required packages.

## Presets

`CMakePresets.json` (all use Ninja and build into `build/`, except the Vagrant one):

| Preset | Compiler | Build type |
|--------|----------|------------|
| `linux-debug` | `/usr/bin/clang` | Debug |
| `linux-release` | `/usr/bin/clang` | Release |
| `windows-vscode-debug`, `windows-vscode-release` | `clang` (needs VS Code's toolchain environment) | Debug / Release |
| `linux-vagrant-debug` | `/usr/lib/llvm-18/bin/clang`, binary dir `/home/vagrant/build` | Debug. Hard-coded paths: VM only |

## Commands

```sh
cmake --preset linux-debug                  # configure into build/
cmake --build build
ctest --test-dir build --output-on-failure
ctest --test-dir build -R cl_queue          # one test
build/santeria                              # engine executable
build/examples/ex_gl_triangle               # examples are ex_<name>
build/bench/b_cl_queue                      # benchmarks are b_<name>
```

Re-run configure after adding or removing a `.c` file: sources are collected with `file(GLOB_RECURSE src/*.c)`.

## Build options

| Option | Default | Effect |
|--------|---------|--------|
| `SANTERIA_CLANG_ENABLE_SANITIZER_ADDRESS` | OFF (Linux only) | `-fsanitize=address` |
| `SANTERIA_CLANG_ENABLE_SANITIZER_THREAD` | OFF (Linux only) | `-fsanitize=thread`. Do not combine with ASan |
| `SANTERIA_PAL_ENABLE_WINDOW_RESIZE` | OFF | Windows are created `RESIZABLE` ([gfx](pal/gfx.md)) |

Compiler flags: `-Wall -Wextra -Werror`, so any warning breaks the build. Sanitizer builds add `-fno-omit-frame-pointer`.

## Targets

| Target | Kind | Sources |
|--------|------|---------|
| `santeria_core` | static library | all of `src/**/*.c` except the two `src/sys/*/main.c` |
| `santeria` | executable | `src/sys/unix/main.c` (or `src/sys/win32/main.c` as a `WIN32` app) |
| `t_<name>` | test executable | `test/t_<name>.c` + vendored Unity |
| `ex_<name>` | example | `examples/ex_<name>.c` |
| `b_<name>` | benchmark | `bench/b_<name>.c` + `benchmark.c` |
| `generate_shader_headers` | custom target (`ALL`) | runs `glsl_header.py` ([pipeline](gl/vulkan/pipeline.md#shader-flow)) |

## Generated files (gitignored, never edit)

| File | Generated from | When |
|------|----------------|------|
| `include/santeria/config.h` | `config.h.in` via `configure_file` | configure. Contains platform, version, git hash, option macros, `SN_LOG_LEVEL_DEFAULT` selection, `strncpy_s`/`fopen_s` availability checks |
| `src/gl/vk/shaders/vk_shader_*.h` | `shader.vert` / `shader.frag` | build |

Both land inside the source tree, so a stale or missing one usually means "re-run configure/build". The `config.h` macros are described in [Core](Core.md) (`SN_CONFIG_DEBUG` is defined when `NDEBUG` is not; `SN_VER_GIT_COMMIT_HASH` comes from `git rev-parse HEAD`).

## Tests

- Framework: vendored Unity (`test/unity/`). Each test file must define `setUp` and `tearDown` and include `test.h`.
- `test/CMakeLists.txt` lists cases in `testCases`: `job_basic`, `cl_queue`, `cl_hashmap`, `cl_list`, `cvar_core`, `cvar_args`, `cvar_configfile`, `fe_main`.
- Tests run with working directory `test/`; `test/files/` fixtures are also copied to the build tree.
- Test targets are compiled with `SN_TEST` (silences logs: see [Core](Core.md#logging-logh-logc)).
- **New test:** create `test/t_<name>.c`, add `<name>` to `testCases`.

## Examples and benchmarks

Examples in `examples/CMakeLists.txt`: `log`, `pal_window`, `pal_input`, `cl_queue`, `job_basic`, `gl_triangle`. Benchmarks: `cl_queue`. To add one, create the source file and append its name to the list in the corresponding `CMakeLists.txt`.

## Adding code

- **New module source:** add `src/<mod>/x.c` and `include/santeria/<mod>/x.h`, then reconfigure.
- **New error code:** append to `snError` in the right section of `error.h` ([Core](Core.md#errors-errorh-errorc)).
- **New cvar:** register through `SN_CVAR_REG_*` ([CVars](CVars.md)).

## Coding conventions

- **Format:** `.clang-format` (Google base, 4-space indent, 80 columns). Lint: `.clang-tidy`. Run clang-format on touched files. `src/cvar/toml.c` is vendored; don't restyle it.
- **Naming:** functions `sn_<module>_camelCase` (`sn_mem_allocatorNew`, `sn_cl_queueEnqueue`); types `snPascalCase` (`snError`, `snQueue`), with fixed-width aliases `snInt32`, `snUInt8`, `snFloat32`, `snBool`; macros, enum values and constants `SN_UPPER_SNAKE`; globals `g_` prefix.
- **Errors:** functions return `snError` (`SN_OK` = 0); results come back through out-parameters. Record messages with `sn_err_setLastError` or `SN_RETURN_ERR`.
- **Allocation:** take an `snMemoryAllocator *`; never call `malloc` directly in engine code. Use `SN_MEM_ZERO`, `SN_MEM_COPY`, `SN_MEM_FREE` ([Memory](Memory.md)).
- **Init APIs** take a params struct passed as a compound literal: `sn_job_init(&(snJobInitParams){...})`.
- **Includes:** every translation unit includes `santeria/prereqs.h`, wrapped in `// clang-format off` / `on` to preserve order. Include what you use; do not rely on transitive includes. Shared forward declarations live in `prereqs.h`.
- **Logging:** `SN_LOG_DEBUG/INFO/WARN/ERROR/FATAL`.
- **License banner:** every source and header starts with the zlib-style banner; copy it from an existing file.
- **Doc comments:** Doxygen-style `/** @brief ... */` on public API in headers.

## Gotchas

- Legacy "Aperture" names survive: `apCVar` (`prereqs.h`), `AP_FRONTEND_H`, `AP_MEMORY_H`, `AP_FE_HELP_MSG`, `AP_GIT_COMMIT_HASH` (CMake variable), `ap_`-prefixed private helpers, and `README.md` examples. Use `sn`/`SN_` going forward.
- `README.md` is stale (Windows-centric, references `aperture`, four presets): trust `CMakePresets.json` and this page.
- `TODO.md` is a milestone log, not a task tracker.
- Log drivers were cancelled: a list-based approach misbehaved with threads; logging stays simple.
- The root allocator in `frontend.c` is a known placeholder.
