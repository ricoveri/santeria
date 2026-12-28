# Frontend and lifecycle

The frontend is the engine's top level: it owns startup order, the (currently minimal) run loop, shutdown order and the process exit code.

| File | Role |
|------|------|
| `include/santeria/frontend.h`, `src/frontend.c` | `sn_fe_main` |
| `src/sys/unix/main.c` | Linux `main` |
| `src/sys/win32/main.c` | Windows `WinMain` |

The two `main.c` files are compiled only into the `santeria` executable; the static library `santeria_core` contains everything else (including `frontend.c`), which is why tests and examples can link the library and call `sn_fe_main` directly.

## Entry points

```c
snError sn_fe_main(int argc, char *argv[]);   // header guard is the legacy AP_FRONTEND_H
void    sn_fe_break(void);                    // ask the main loop to stop
```

- **Unix** (`src/sys/unix/main.c`): `int main(argc, argv) { return sn_fe_main(argc, argv); }`. The `snError` value is the process exit status.
- **Windows** (`src/sys/win32/main.c`): a `WinMain` (the executable is a `WIN32` subsystem app) that converts `GetCommandLineW` with `CommandLineToArgvW` into UTF-8 `argv`, calls `sn_fe_main`, and frees the converted arguments.

## Startup, run, shutdown

```mermaid
flowchart TD
    M[sn_fe_main] --> V{argc >= 1 and argv?}
    V -- no --> E1[return SN_ERR_FE_INVALID_ARGV]
    V -- yes --> I[sn_fe_init]
    I --> R[sn_fe_run, only if init OK]
    R --> S[sn_fe_shutDown always]
    I --> S
    S --> L{err != SN_OK}
    L -- help requested --> H[print help to stderr]
    L -- other --> ER[log last error]
```

### Init order (`sn_fe_init`)

1. Log level: `sn_log_setLevel(SN_LOG_LEVEL_DEFAULT)`.
2. **Memory.** Eight STDC allocators: `root` (currently unused), `cvar`, `pal_core`, `pal_gfx`, `job`, `threadpool`, `scene`, `gl`. Planned: a stack root allocator with per-subsystem pools (`FIXME`).
3. **CVars.** `sn_cvar_init` with `parse_cmd_line = true` and `setup_defaults = true`. See [CVars](CVars.md).
4. **PAL.** `sn_pal_init` with the `pal_core` and `pal_gfx` allocators ([PAL](pal/README.md)).
5. **Renderer.** `sn_gl_init` with the `gl` allocator ([GL](gl/README.md)). Opens the window. It comes before any scene, so `on_start` can create meshes.
6. **Jobs.** `sn_job_init` with `num_workers = sn_cpu_getNumCores()`, the `job` and `threadpool` allocators ([job](pal/job.md)).
7. **Scene.** `sn_scene_init` with the `scene` allocator ([Scene](Scene.md)).

Not started by the frontend (all marked `FIXME`): input ([input](pal/input.md)), audio.

### Run (`sn_fe_run`)

1. Start the job system (`sn_job_start`; nothing is scheduled).
2. Create a temporary scene (`sn_scene_createScene`, all callbacks `NULL`; `FIXME`).
3. Run the main loop on the main thread until the platform reports `SN_PAL_EVT_QUIT` or `sn_fe_break()` was called (checked at the top of each iteration). Each iteration computes `deltaTime` in seconds from `sn_time_getTicksNS` (integer nanosecond subtraction, then converted; not clamped), polls platform events, then calls `sn_scene_updateScene(scene, deltaTime)`, `sn_scene_submitScene(scene)` (an error is logged) and `sn_gl_renderOneFrame()` (an error ends the loop and is returned).
4. `sn_fe_jobShutdown`: `sn_job_halt()` then `sn_job_join()` (skipped if the job system was never initialized). The halt is a stopgap (`FIXME`) so the main thread is not blocked by the job system.
5. Destroy the scene (`sn_scene_destroyScene`).

### Shutdown order (`sn_fe_shutDown`, always runs, even after a failed init)

1. `sn_scene_shutDown`
2. `sn_fe_jobShutdown` (halt and join jobs), then `sn_job_shutDown`
3. `sn_gl_shutDown`
4. `sn_pal_shutDown`
5. `sn_cvar_shutDown`
6. Destroy allocators in reverse creation order (threadpool, job, pal_gfx, pal_core, cvar, root), then `scene`, then `gl`.

Each of these tolerates being called when its init never ran.

## Exit codes and help

`sn_fe_main` returns the first failing `snError`:

| Result | Cause | Output |
|--------|-------|--------|
| `SN_OK` (0) | Clean run | – |
| `SN_ERR_FE_INVALID_ARGV` | `argc < 1` or `argv == NULL` | Logs "No command-line arguments provided." |
| `SN_ERR_CVAR_HELP_REQUESTED` | `-h` / `--help`, or any argument parse failure | Prints the help text to **stderr** |
| other | Any init error | Logs `ERROR: <last error message>` |

Help text (`AP_FE_HELP_MSG`, legacy prefix):

```
Usage: santeria [options]
Options:
  -h, --help  Display this help message
  -c, --config <file>  Specify a configuration file
```

A missing config file is not an error ([CVars](CVars.md#initialization-flow-sn_cvar_init)).

## Running

```sh
build/santeria                      # defaults
build/santeria -c config.toml       # with a config file
build/santeria -h                   # help, exits with SN_ERR_CVAR_HELP_REQUESTED
```

Test: `test/t_fe_main.c` exercises invalid argv, normal start, config files and the help flag. It needs a display and a Vulkan driver, like the `gl_*` tests.
