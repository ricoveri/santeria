# Memory

Allocator handles. Engine code never calls `malloc` directly: every module takes an `snMemoryAllocator *` and allocates through it.

Header: `santeria/memory/memory.h` (include guard is still the legacy `AP_MEMORY_H`).
Sources: `src/memory/mem_core.c`, `src/memory/mem_malloc_null.c`, `src/memory/mem_internal.h`.

## Concepts

An allocator is an opaque heap object holding a pair of function pointers (`malloc`, `free`). Two types exist:

| Type | `malloc` | `free` | Purpose |
|------|----------|--------|---------|
| `SN_MALLOC_TYPE_STDC` | libc `malloc` | libc `free` | Normal use |
| `SN_MALLOC_TYPE_NULL` | always returns `NULL` | no-op | Failure injection in tests: every allocation fails with `SN_ERR_MEM_NULL` |

This indirection exists so modules can be tested against allocation failure and so alternative allocators (arena, pool) can be added later without touching callers. A stack root allocator with per-subsystem pools is planned but not implemented: `frontend.c` currently creates a single STDC allocator (marked `FIXME`).

## Implementation

```c
typedef struct snMemoryAllocator {
#ifdef SN_MEM_DEBUG_MALLOC           // defined when SN_CONFIG_DEBUG
    _Atomic snInt64 malloc_count;    // +1 per successful alloc, -1 per free
#endif
    void *buffer;                    // reserved for future allocators; NULL today
    void *(*malloc)(size_t size);
    void (*free)(void *ptr);
} snMemoryAllocator;
```

- The allocator object itself is created with libc `malloc` and zeroed with `SN_MEM_ZERO`; it is destroyed with libc `free`.
- `malloc_count` is atomic, so threads can share an allocator. It exists only in debug builds. Nothing reads it yet (no leak report); it is a debugging hook.
- `sn_mem_calloc` calls the allocator's `malloc` for `num * size` bytes and then `memset`s. The multiplication is **not** overflow-checked.
- Allocation failure sets the last error ("Memory: Failed to allocate memory") and returns `SN_ERR_MEM_NULL`; the out pointer is left `NULL`.
- Argument checks use `SN_ASSERT` and disappear in release builds.

## API reference

### Macros

| Macro | Expansion |
|-------|-----------|
| `SN_MEM_ZERO(ptr, size)` | `memset(ptr, 0, size)` |
| `SN_MEM_COPY(dst, src, size)` | `memcpy(dst, src, size)` |
| `SN_MEM_FREE(alloc, ptr)` | `if (ptr) { sn_mem_free(alloc, ptr); ptr = NULL; }`. Note argument order is **allocator first**. `ptr` is evaluated several times and assigned, so it must be an lvalue. Expands to an unbraced `if`: do not use it as the body of an `if`/`else` without braces |

### Types

```c
typedef enum {
    SN_MALLOC_TYPE_NULL,
    SN_MALLOC_TYPE_STDC,
} snMemoryAllocatorType;
```

### Functions

```c
snError sn_mem_allocatorNew(snMemoryAllocator **mem_allocator,
                            snMemoryAllocatorType type);
```
Creates an allocator. Asserts `mem_allocator != NULL`. Returns `SN_OK`, or `SN_ERR_MEM_ALLOC_NEW` if the handle itself cannot be allocated.

```c
void sn_mem_allocatorDestroy(snMemoryAllocator *mem_allocator);
```
Frees the handle. `NULL` is accepted. Blocks allocated through it are not freed or tracked.

```c
snError sn_mem_malloc(snMemoryAllocator *mem_allocator, void **ptr, size_t size);
```
Allocates `size` bytes into `*ptr`. Asserts allocator, its `malloc`, `ptr` non-NULL and `size > 0`. Returns `SN_OK` or `SN_ERR_MEM_NULL`.

```c
snError sn_mem_calloc(snMemoryAllocator *mem_allocator, void **ptr,
                      size_t num, size_t size);
```
Zero-initialized array allocation. Asserts `num > 0` and `size > 0` (it does not assert `ptr`). Returns `SN_OK` or `SN_ERR_MEM_NULL`.

```c
void sn_mem_free(snMemoryAllocator *mem_allocator, void *ptr);
```
Frees through the allocator. Asserts allocator and `ptr` non-NULL (use `SN_MEM_FREE` for the NULL-tolerant form).

### Internal (`mem_internal.h`)

```c
void *sn_mem_null_malloc(size_t size);   // returns NULL
void  sn_mem_null_free(void *ptr);       // no-op
```
Backends of `SN_MALLOC_TYPE_NULL`.

## Usage

```c
snMemoryAllocator *alloc = NULL;
SN_ASSERT(sn_mem_allocatorNew(&alloc, SN_MALLOC_TYPE_STDC) == SN_OK);

int *arr = NULL;
if (sn_mem_calloc(alloc, (void **)&arr, 16, sizeof(int)) == SN_OK) {
    arr[0] = 42;
    SN_MEM_FREE(alloc, arr);
}

sn_mem_allocatorDestroy(alloc);
```

Failure test pattern (from the collection tests): create a `SN_MALLOC_TYPE_NULL` allocator, pass it to a constructor, expect the module's `*_NEW` error.
