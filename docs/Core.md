# Core utilities

Small, dependency-free building blocks used by every other module: fixed-width types, compile-time limits, the shared prerequisites header, error reporting, logging and whole-file reading.

| Header | Source | Purpose |
|--------|--------|---------|
| `santeria/types.h` | – | Fixed-width type aliases |
| `santeria/limits.h` | – | Compile-time size limits |
| `santeria/prereqs.h` | – | Common include, `SN_ASSERT`, `SN_STATIC_ASSERT`, warning-suppression macros, forward declarations |
| `santeria/config.h` | generated | Platform, version and option macros (see [Building](Building.md)) |
| `santeria/error.h` | `src/error.c` | `snError` codes and last-error message buffer |
| `santeria/log.h` | `src/log.c` | Leveled logging |
| `santeria/file.h` | `src/file.c` | Read a whole file into memory |

---

## Types (`types.h`)

| Alias | Underlying type |
|-------|-----------------|
| `snInt8`, `snInt16`, `snInt32`, `snInt64` | `int8_t` … `int64_t` |
| `snUInt8`, `snUInt16`, `snUInt32`, `snUInt64` | `uint8_t` … `uint64_t` |
| `snFloat32` | `float` |
| `snFloat64` | `double` |
| `snFloat128` | `long double` (size is platform dependent) |
| `snBool` | `bool` |

---

## Limits (`limits.h`)

| Macro | Value | Used by |
|-------|-------|---------|
| `SN_CVAR_MAX_NAME_LEN` | 64 | Max cvar name length |
| `SN_CVAR_MAP_SIZE` | 128 | Max number of cvars (hash map capacity) |
| `SN_CVAR_MAX_STR_SIZE` | 64 | Max cvar string value length |
| `SN_JOB_NAME_MAX_LEN` | 32 | Job name buffer |
| `SN_ERR_MAX_LEN` | 512 | Last-error message buffer |
| `SN_THREAD_WORKER_NAME_MAX_LEN` | 32 | Worker thread name |
| `SN_THREAD_MAX_WORKERS` | 32 | Max thread-pool workers |
| `SN_ACTION_INPUT_BINDING_MAX` | 512U | Max input bindings per context |
| `SN_IN_ACTION_ID_NOOP` | 0U | Reserved "no action" id |
| `SN_IN_ACTION_ID_MIN` | 15U | Lowest user action id |
| `SN_IN_ACTION_ID_MAX` | 255U | Highest user action id |
| `SN_GL_MAX_FRAMES_IN_FLIGHT` | 2 | Renderer frames in flight |
| `SN_GL_MAX_SWAPCHAIN_IMAGES` | 8 | Swapchain image array capacity |

---

## Prerequisites header (`prereqs.h`)

Every translation unit includes it first, wrapped in `// clang-format off` / `on` so include order is kept. It:

1. Includes the generated `config.h` and `<stddef.h>` (`NULL`, `size_t`, `ptrdiff_t`).
2. Defines the warning-suppression helpers (clang only; empty otherwise):
   - `SANTERIA_CLANG_SUPPRESS_WARNING_PUSH`
   - `SANTERIA_CLANG_SUPPRESS_WARNING(w)`
   - `SANTERIA_CLANG_SUPPRESS_WARNING_POP`
   - `SANTERIA_CLANG_SUPPRESS_WARNING_WITH_PUSH(w)` – push + ignore `w` in one step. Typically paired with `_POP`, e.g. around a `switch` without `default` using `-Wswitch-default`.
3. Defines `SN_ASSERT(x)` as `assert(x)`. Argument checks in engine code use it, so they vanish when `NDEBUG` is defined.
   It also defines `SN_STATIC_ASSERT(cond, msg)` as `_Static_assert(cond, msg)`: a compile-time check (for example on struct sizes) that fails the build, costs nothing at runtime and ignores `NDEBUG`.
4. Includes `types.h`.
5. Forward-declares shared types: `snHashMap`, `snHashMapIterator`, `snQueue`, `apCVar` (legacy "Aperture" prefix), `snMemoryAllocator`, `snPALGraphicsContext`, `snFileBuffer`.

---

## Errors (`error.h`, `error.c`)

### Model

Fallible functions return an `snError`. `SN_OK` is `0`. Results are delivered through pointer out-parameters. A human-readable message for the most recent failure is kept in a single global buffer (`g_last_error`, `SN_ERR_MAX_LEN` bytes). The buffer is **not thread-local and not locked**: concurrent failures on different threads can overwrite each other.

```c
if (sn_mem_malloc(alloc, &p, 64) != SN_OK) {
    SN_LOG_ERROR("%s", sn_err_getLastError());
}
```

### `SN_RETURN_ERR(err_code, ...)`

Expands to `sn_err_setLastError(__VA_ARGS__); return err_code`. It is two statements: always use it inside braces, never as the sole body of an unbraced `if`.

### `snError`

Grouped by module. New codes are appended in the matching section.

| Group | Codes |
|-------|-------|
| General | `SN_OK`, `SN_ERR_INOP` (inoperative / not implemented) |
| PAL | `SN_ERR_PAL_INIT`, `SN_ERR_PAL_GFX_CTX_NEW`, `SN_ERR_PAL_GFX_GET_VK_INST_EXT`, `SN_ERR_PAL_GFX_CREATE_VK_SURFACE`, `SN_ERR_PAL_GFX_GET_CTX_SIZE`, `SN_ERR_PAL_GFX_CTX_SHOW`, `SN_ERR_PAL_GFX_CTX_PRESENT`, `SN_ERR_PAL_THREAD_INIT`, `SN_ERR_PAL_THREAD_MUTEX_INIT`, `SN_ERR_PAL_THREAD_COND_INIT`, `SN_ERR_PAL_JOB_WAIT`, `SN_ERR_PAL_JOB_WAIT_IN_JOB`, `SN_ERR_IN_BIND_ACTION`, `SN_ERR_IN_GET_ACTION_STATUS` |
| Memory | `SN_ERR_MEM_ALLOC_NEW`, `SN_ERR_MEM_NULL` |
| Collections | `SN_ERR_CL_QUEUE_{NEW,DESTROY,ENQUEUE,DEQUEUE}`, `SN_ERR_CL_HMAP_{NEW,INSERT,REMOVE,GET}`, `SN_ERR_CL_LIST_{NEW,INSERT,REMOVE,GET}` |
| CVar | `SN_ERR_CVAR_INIT`, `SN_ERR_CVAR_HELP_REQUESTED`, `SN_ERR_CVAR_NOT_FOUND`, `SN_ERR_CVAR_SET`, `SN_ERR_CVAR_INTEGRITY`, `SN_ERR_CVAR_PARSE_ARGS`, `SN_ERR_CVAR_CONFIG_FILE`, `SN_ERR_CVAR_CONFIG_TOML_VALUE` |
| Frontend | `SN_ERR_FE_INVALID_ARGV` |
| File | `SN_ERR_FILE_OPEN`, `SN_ERR_FILE_SEEK`, `SN_ERR_FILE_READ` |
| Renderer | `SN_ERR_VK_INSTANCE_CREATE`, `SN_ERR_VK_VALIDATION_LAYERS_UNAVAILABLE`, `SN_ERR_VK_DEBUG_MESSENGER`, `SN_ERR_VK_NO_PHYSICAL_DEVICES`, `SN_ERR_VK_NO_SUITABLE_PHYSICAL_DEVICE`, `SN_ERR_VK_LOGICAL_DEVICE_CREATE`, `SN_ERR_VK_NO_SUITABLE_QUEUE_FAMILIES`, `SN_ERR_VK_SWAPCHAIN_CREATE`, `SN_ERR_VK_SWAPCHAIN_CREATE_FRAMEBUFFERS`, `SN_ERR_VK_IMAGE_VIEW_CREATE`, `SN_ERR_VK_SHADER_MODULE_CREATE`, `SN_ERR_VK_SHADER_COMPILE`, `SN_ERR_VK_PIPELINE_LAYOUT_CREATE`, `SN_ERR_VK_PIPELINE_RENDERPASS_CREATE`, `SN_ERR_VK_PIPELINE_CREATE`, `SN_ERR_VK_COMMAND_POOL_CREATE`, `SN_ERR_VK_COMMAND_BUFFER_CREATE`, `SN_ERR_VK_COMMAND_BUFFER_REC_BEGIN`, `SN_ERR_VK_COMMAND_BUFFER_REC_END`, `SN_ERR_VK_SYNC_PRIMITIVES_CREATE`, `SN_ERR_VK_DRAW_FRAME`, `SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED`, `SN_ERR_VK_DRAW_WINDOW_MINIMIZED`, `SN_ERR_VK_BUFFER_CREATE`, `SN_ERR_VK_MEMORY_ALLOC`, `SN_ERR_VK_BUFFER_UPLOAD`, `SN_ERR_GL_NOT_INITIALIZED`, `SN_ERR_GL_MESH_INVALID`, `SN_ERR_GL_FRAME_NOT_STARTED`, `SN_ERR_GL_FRAME_ALREADY_STARTED`, `SN_ERR_GL_INVALID_ARGUMENT` |

`SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED` and `SN_ERR_VK_DRAW_WINDOW_MINIMIZED` are not failures: `sn_gl_frameBegin` returns them to say "skip this frame" (the swapchain was just rebuilt, see [Swapchain](gl/vulkan/swapchain.md), or the window is minimized). See [GL](gl/README.md#frame-submission).

### Functions

```c
const char *sn_err_getLastError(void);
```
Returns the internal message buffer. Never `NULL`; empty string before any error is recorded. Do not free or modify.

```c
void sn_err_setLastError(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
```
`vsnprintf`s into the buffer. On an encoding error the message becomes `"Encoding error"`; if the formatted text would exceed `SN_ERR_MAX_LEN` it is replaced by `"Message truncated"` (not cut short). Uses `strncpy_s` when `SN_HAS_strncpy_s` is defined, otherwise `strncpy`. The `format` attribute makes the compiler check `fmt` against the arguments.

---

## Logging (`log.h`, `log.c`)

### Levels

```c
typedef enum {
    SN_LOG_LEVEL_DEBUG = 0,
    SN_LOG_LEVEL_INFO,
    SN_LOG_LEVEL_WARN,
    SN_LOG_LEVEL_ERROR,
    SN_LOG_LEVEL_FATAL,
    SN_LOG_LEVEL_TEST,   // unit tests only: suppresses everything
} snLogLevel;
```

A message is printed when its level is `>=` the current level. The initial level (`SN_LOG_LEVEL_DEFAULT`) comes from `config.h`:

| Condition | Default level |
|-----------|---------------|
| `SN_TEST` defined | `SN_LOG_LEVEL_TEST` |
| debug build (`SN_CONFIG_DEBUG`, i.e. no `NDEBUG`) | `SN_LOG_LEVEL_DEBUG` |
| otherwise | `SN_LOG_LEVEL_INFO` |

Because `SN_LOG_LEVEL_TEST` is the highest value, setting it as the current level silences every real level.

The default is baked into `log.c` when it is compiled, so it follows the flags of the `santeria_core` library, not those of a test executable. Test targets define `SN_TEST` (and `test.h` redefines the macro), but that affects only the test's own translation units; library logs in tests are silenced only if `sn_log_setLevel` is called (the frontend calls it with the compiled-in default).

### Macros

| Macro | Behavior |
|-------|----------|
| `SN_LOG_DEBUG(...)` | Expands to nothing unless `SN_CONFIG_DEBUG` |
| `SN_LOG_INFO(...)`, `SN_LOG_WARN(...)`, `SN_LOG_ERROR(...)`, `SN_LOG_FATAL(...)` | Call `sn_log_msg` with `__func__` and `__LINE__` |
| `SN_LOG_TEST(...)` | No-op |
| `SN_LOG_MSG_SIZE` | 1024: formatted message buffer size (longer messages are truncated by `vsnprintf`) |

### Output format

```
[INFO] function_name:123: message
```

`DEBUG`, `INFO`, `WARN` go to `stdout`; `ERROR` and `FATAL` go to `stderr`. `FATAL` only logs; it does not abort. No timestamps, no thread id, no sinks (log drivers were deliberately dropped because a list-based design misbehaved under threads). The level variable is a plain global: `sn_log_setLevel` is not synchronized.

### Functions

```c
void sn_log_setLevel(snLogLevel level);
void sn_log_msg(snLogLevel level, const char *func, snInt16 line,
                const char *fmt, ...) __attribute__((format(printf, 4, 5)));
```
`sn_log_msg` is normally called through the macros. `line` is `snInt16`, so line numbers above 32767 would wrap.

---

## File reading (`file.h`, `file.c`)

```c
typedef struct snFileBuffer {
    char  *data;   // allocated by the caller-supplied allocator
    size_t size;   // bytes in data (no terminating NUL is added)
} snFileBuffer;

snError sn_file_read(const char *path, snFileBuffer *buffer,
                     snMemoryAllocator *allocator);
```

Reads the whole file in binary mode (`"rb"`).

Implementation: open (`fopen_s` when `SN_HAS_fopen_s`, else `fopen`) → `fseek` to end → `ftell` → `fseek` back to start → `sn_mem_malloc(size)` → `fread` → `fclose`.

| Result | Meaning |
|--------|---------|
| `SN_OK` | `buffer->data`/`size` filled. Caller frees with `SN_MEM_FREE(allocator, buffer->data)` |
| `SN_ERR_FILE_OPEN` | Cannot open |
| `SN_ERR_FILE_SEEK` | Seek failed |
| `SN_ERR_FILE_READ` | Allocation failed, or short read (data is freed on short read) |

Notes:
- `path`, `buffer` and `allocator` are asserted non-NULL.
- The data is **not** NUL-terminated. Callers that treat it as text must add the terminator themselves.
- An empty file trips the `size > 0` assertion in `sn_mem_malloc` (debug builds).
- `ftell` returning `-1` is not checked.

Used by the TOML config loader and the Vulkan shader code.
