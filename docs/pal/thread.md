# PAL: threads (mutex and worker pool)

A mutex wrapper and a fixed-size pool of worker threads, both on SDL3. The pool is the execution engine of the [job system](job.md); it has no API for submitting work itself: workers pull jobs with `sn_job_dequeue()`.

Header: `santeria/pal/pal_thread.h` · Source: `src/pal/pal_thread.c`

Constants (`limits.h`): `SN_THREAD_MAX_WORKERS` = 32, `SN_THREAD_WORKER_NAME_MAX_LEN` = 32.

## Concepts

Pool lifecycle:

```mermaid
stateDiagram-v2
    [*] --> Initialized: sn_threadpool_init (allocates worker records, no threads yet)
    Initialized --> Running: sn_threadpool_start (creates threads, active = true)
    Running --> Halted: sn_threadpool_halt (active = false)
    Halted --> Joined: sn_threadpool_join (SDL_WaitThread each worker)
    Joined --> Running: sn_threadpool_start
    Joined --> [*]: sn_threadpool_shutDown
    Initialized --> [*]: sn_threadpool_shutDown
```

"Halted" is the initial state too: `sn_threadpool_hasHalted()` is `true` until the first successful `start`.

## Implementation

```c
typedef struct snMutex { SDL_Mutex *mutex; } snMutex;

typedef struct {
    SDL_Thread *thread;
    SDL_ThreadID thread_id;
    snUInt64 id;                                // 0..n-1
    char name[SN_THREAD_WORKER_NAME_MAX_LEN];   // "worker-<id>"
} snWorkerThread;

static snWorkerThread *g_worker_pool[SN_THREAD_MAX_WORKERS];
static snUInt8 g_threadpool_num_workers;
static snMemoryAllocator *g_threadpool_malloc;
static snBool g_threadpool_isActive;            // plain bool, not atomic
```

Worker loop (`sn_threadpool_worker_fn`):

```c
while (g_threadpool_isActive) {
    job = sn_job_dequeue();          // locks the job-queue mutex
    if (job) { build snJobContext; job->func(&ctx); sn_job_destroy(job); }
}
```

Consequences:
- **Workers busy-wait.** When the queue is empty they spin on `sn_job_dequeue`, burning one core each (there is no condition variable or sleep).
- A worker re-checks `g_threadpool_isActive` only between jobs; a running job is never interrupted. A job may itself call `sn_job_halt()` (the example does).
- `g_threadpool_isActive` is a plain `snBool` shared across threads (no atomics or lock); it works in practice but is a data race by the C memory model.
- The mutexes (`snMutex`) and worker records are allocated from the pool allocator passed in `snThreadInitParams.malloc`. That allocator must be set up by `sn_threadpool_init` before `sn_thread_mutexNew` works, so the mutex API is only usable after pool init (`SN_ASSERT(g_threadpool_malloc != NULL)`).
- `sn_threadpool_shutDown` does **not** clear the active flag before waiting on threads: halt (and normally join) first, otherwise it waits forever on workers that never exit.
- `sn_threadpool_start` asserts `num_workers > 0`; on a thread-creation failure it clears the active flag and returns `SN_ERR_PAL_THREAD_INIT`, but threads already created keep running until they observe the flag.

## API reference

### Mutex

```c
typedef struct snMutex snMutex;

snError sn_thread_mutexNew(snMutex **mutex);
void    sn_thread_mutexFree(snMutex *mutex);
void    sn_thread_mutexLock(snMutex *mutex);
void    sn_thread_mutexUnlock(snMutex *mutex);
```

| Function | Notes |
|----------|-------|
| `sn_thread_mutexNew` | Allocates and creates an `SDL_Mutex`. Errors: allocator error, or `SN_ERR_PAL_THREAD_MUTEX_INIT` (SDL failure; the block is freed). |
| `sn_thread_mutexFree` | `NULL`-tolerant (logs at debug). Destroys and frees. |
| `sn_thread_mutexLock` | Blocks. Asserts non-NULL. SDL3 mutexes are reentrant, so the same thread may lock twice (and must unlock twice). |
| `sn_thread_mutexUnlock` | No assertion on `mutex`. |

### Pool

```c
typedef struct snThreadInitParams {
    snUInt8 num_workers;        // 1..SN_THREAD_MAX_WORKERS
    snMemoryAllocator *malloc;  // pool allocator
} snThreadInitParams;

snError sn_threadpool_init(snThreadInitParams *params);
snError sn_threadpool_start(void);
snBool  sn_threadpool_hasHalted(void);
void    sn_threadpool_halt(void);
void    sn_threadpool_join(void);
void    sn_threadpool_shutDown(void);
```

| Function | Behavior |
|----------|----------|
| `sn_threadpool_init` | Allocates one zeroed `snWorkerThread` per worker; no threads are created. Asserts non-NULL params/allocator, `num_workers > 0`, PAL initialized. Error `SN_ERR_PAL_THREAD_INIT` if `num_workers > SN_THREAD_MAX_WORKERS`; allocator error otherwise. |
| `sn_threadpool_start` | Sets active, creates threads named `worker-<n>`. Error `SN_ERR_PAL_THREAD_INIT`. |
| `sn_threadpool_hasHalted` | `!g_threadpool_isActive`. |
| `sn_threadpool_halt` | Logs a warning, clears the active flag. Workers exit after their current job. Does not wait. |
| `sn_threadpool_join` | `SDL_WaitThread` on every worker, then NULLs the thread handle. Blocks until all workers exit, so call after `halt`. |
| `sn_threadpool_shutDown` | Waits for any still-unjoined thread, frees the worker records, zeroes all globals. |

Declared in the header but not implemented: spin lock and atomic int (`apSpinLock`, `apAtomicInt`, commented out with `FIXME`).

Thread-safety: the pool API itself is for the owning (main) thread.
