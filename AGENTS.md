# AGENTS.md

Guidance for AI coding agents working in this repository.

## What this is

Santería: a game engine written in C17 (started 2024, being revived on branch `feat/revive`). Formerly named "Aperture" (see Gotchas). Current state: window + input via SDL3, Vulkan triangle renderer, job/thread system, collections, cvar config system. Roadmap and milestone status live in [TODO.md](TODO.md) (milestones 1-4 done; 5 and 6 open: mouse/gamepad input, vertex buffers, LICENSE, README). Per-module design notes are in [docs/](docs/).

## Toolchain and first-time setup

- **clang >= 18.1 only.** Other compilers fail at configure time (`cmake/compiler.cmake`).
- **64-bit only. Linux and Windows only.** macOS is rejected (`cmake/platform.cmake`).
- CMake >= 3.25, Ninja, `python3` (shader header generation).
- SDL3 (with Vulkan support) and xxHash must be installed system-wide; `find_package(... CONFIG)` in `cmake/deps.cmake` must locate them.
- Vulkan SDK (LunarG) must be installed system-wide, including `shaderc_combined`.
- `Vagrantfile` builds and tests from scratch on Ubuntu; use it as the reference for required packages.

## Build, test, run

```sh
cmake --preset linux-debug            # configure into build/ (also: linux-release)
cmake --build build
ctest --test-dir build --output-on-failure
ctest --test-dir build -R cl_queue    # a single test
build/santeria                        # engine executable
build/examples/ex_gl_triangle         # examples are ex_<name>
```

- Windows presets: `windows-vscode-debug` / `windows-vscode-release` (need VS Code's toolchain env).
- `linux-vagrant-debug` has hard-coded `/home/vagrant` paths; only for the VM.
- Sanitizers (Linux): `-DSANTERIA_CLANG_ENABLE_SANITIZER_ADDRESS=ON` or `-DSANTERIA_CLANG_ENABLE_SANITIZER_THREAD=ON`. Do not combine.
- Other option: `-DSANTERIA_PAL_ENABLE_WINDOW_RESIZE=ON`.
- Builds use `-Wall -Wextra -Werror`. Any warning breaks the build.
- Re-run configure after adding or removing a `.c` file: sources are `GLOB_RECURSE`d.

## Layout

| Path | Purpose |
|------|---------|
| `include/santeria/` | Public headers, mirrored by module subdirs |
| `src/frontend.c` | `sn_fe_main`: init order is log, allocators, cvar, PAL, jobs; then game loop; shutdown in reverse |
| `src/sys/{unix,win32}/main.c` | Executable entry points; excluded from the library |
| `src/pal/` | Platform abstraction on SDL3: window/gfx ctx, input, threads, jobs, cpu, time, Vulkan surface |
| `src/gl/`, `src/gl/vk/` | Renderer. Vulkan: instance, devices, swapchain (recreation), pipeline, command buffers, frames in flight |
| `src/memory/` | Allocator handles (`SN_MALLOC_TYPE_STDC`, `SN_MALLOC_TYPE_NULL` for failure tests) |
| `src/collection/` | Queue, list, hashmap (xxHash) |
| `src/cvar/` | Config variables: defaults, CLI args, TOML file (`toml.c` is vendored; don't restyle) |
| `src/{log,error,file}.c` | Logging, last-error buffer, file reading |
| `test/` | Unity tests `t_<name>.c`, fixtures in `test/files/`, vendored `test/unity/` |
| `examples/`, `bench/` | `ex_<name>.c` demos; `b_<name>.c` benchmarks |
| `cmake/` | Platform, compiler, options, deps, generated-config logic |

Targets: static lib `santeria_core`, exe `santeria`, tests `t_<name>`, examples `ex_<name>`.

## Generated files (gitignored, never edit)

- `include/santeria/config.h`, generated from `config.h.in` at configure time (git hash, platform, options).
- `src/gl/vk/shaders/vk_shader_*.h`, generated from `shader.vert` / `shader.frag` by `glsl_header.py`. Shaders are embedded as strings and compiled at runtime with shaderc. Edit the `.vert`/`.frag` sources only.

Both land inside the source tree, so a stale or missing one usually means "re-run configure/build".

## Coding conventions

- Format: `.clang-format` (Google base, 4-space indent, 80 cols). Lint: `.clang-tidy`. Run clang-format on files you touch.
- Functions: `sn_<module>_camelCase`, e.g. `sn_mem_allocatorNew`, `sn_cl_queueEnqueue`.
- Types: `snPascalCase` (`snError`, `snQueue`); fixed-width aliases `snInt32`, `snUInt8`, `snBool`, `snFloat32`.
- Macros, enum values, constants: `SN_UPPER_SNAKE`. Globals: `g_` prefix.
- Errors: functions return `snError` (`SN_OK` = 0). Results come back through pointer out-params. Record a message with `sn_err_setLastError(fmt, ...)` or `SN_RETURN_ERR(code, fmt, ...)`. New codes go in `include/santeria/error.h` under the matching module section.
- Allocation: take an `snMemoryAllocator *` parameter; never call `malloc` directly in engine code. Use `SN_MEM_ZERO` / `SN_MEM_COPY` / `SN_MEM_FREE`.
- Init APIs take a params struct, passed as a compound literal (`sn_job_init(&(snJobInitParams){...})`).
- Includes: every translation unit includes `santeria/prereqs.h`, wrapped in `// clang-format off` / `on` so order is preserved. Include what you use directly; no relying on transitive includes. Forward declarations of shared types live in `prereqs.h`.
- Logging: `SN_LOG_DEBUG/INFO/WARN/ERROR/FATAL`. Tests define `SN_TEST`, which silences logs.
- Every source and header starts with the zlib-style license banner; copy it from an existing file.
- Doc comments: Doxygen-style `/** @brief ... */` on public API in headers.
- Docs: `docs/` is a detailed per-module reference (start at `docs/README.md`). When you change a module's public API, behavior, limits or internals, update its page in the same change.

## Common tasks

- **New test**: create `test/t_<name>.c` (must define `setUp` and `tearDown`; include `test.h`), then add `<name>` to `testCases` in `test/CMakeLists.txt`. Tests run with cwd `test/`.
- **New example**: `examples/ex_<name>.c`, add `<name>` to `examples` in `examples/CMakeLists.txt`.
- **New module source**: add `src/<mod>/x.c` and `include/santeria/<mod>/x.h`; reconfigure.
- **New error code**: append to `snError` in the right section of `error.h`.

## Gotchas

- Legacy "Aperture" naming survives in places: `apCVar` in `prereqs.h`, `AP_FRONTEND_H`, `AP_FE_HELP_MSG`, `AP_GIT_COMMIT_HASH`, and `README.md` examples (`ap_`, `apResult`). The `sn`/`SN_` prefix is the standard going forward. Don't copy the old names into new code; rename opportunistically only when asked.
- `README.md` is stale (Windows-centric, references `aperture`, four presets). Trust `CMakePresets.json` and this file.
- `TODO.md` is a milestone log, not a task tracker; some entries are inconsistent (e.g. milestone ordering).
- Log drivers were cancelled: a list-based approach misbehaved with threads. Logging stays simple.
- Memory allocation in `frontend.c` is a known placeholder (`FIXME`: planned stack root allocator plus per-subsystem pools).
- Direct pushes to `master` are the norm for this repo owner, but do not commit or push unless asked.
