# PAL: threads (mutex, condition and worker pool)

A mutex wrapper, a condition-variable wrapper and a fixed-size pool of worker threads, both on SDL3. The pool is the execution engine of the [job system](job.md); it has no API for submitting work itself: workers pull jobs with `sn_job_dequeue()`.

Header: `santeria/pal/pal_thread.h` · Source: `src/pal/pal_thread.c`

Constants (`limits.h`): `SN_THREAD_MAX_WORKERS` = 32, `SN_THREAD_WORKER_NAME_MAX_LEN` = 32.

## Concepts

Pool lifecycle:

```mermaid
stateDiagram-v2
    [*] --> Initialized: sn_threadpool_init (allocates worker records, no threads yet)
    Initialized --> Running: sn_threadpool_start (creates threads, active = true)
    Running --> Halted: sn_threadpool_halt (active = false, wakes sleeping workers)
    Halted --> Joined: sn_threadpool_join (SDL_WaitThread each worker)
    Joined --> Running: sn_threadpool_start
    Joined --> [*]: sn_threadpool_shutDown
    Initialized --> [*]: sn_threadpool_shutDown
```

"Halted" is the initial state too: `sn_threadpool_hasHalted()` is `true` until the first successful `start`.

## Implementation

```c
typedef struct snMutex { SDL_Mutex *mutex; } snMutex;
typedef struct snAtomicInt { snInt32 value; } snAtomicInt;   // same layout as SDL_AtomicInt (static-asserted)
typedef struct snCondition { SDL_Condition *condition; } snCondition;

typedef struct {
    SDL_Thread *thread;
    SDL_ThreadID thread_id;
    snUInt64 id;                                // 0..n-1
    char name[SN_THREAD_WORKER_NAME_MAX_LEN];   // "worker-<id>"
} snWorkerThread;

static snWorkerThread *g_worker_pool[SN_THREAD_MAX_WORKERS];
static snUInt8 g_threadpool_num_workers;
static snMemoryAllocator *g_threadpool_malloc;
static snAtomicInt g_threadpool_isActive;       // 0 = halted
static snCondition *g_threadpool_workCond;      // idle workers sleep here
```

Worker loop (`sn_threadpool_worker_fn`):

```c
while (sn_thread_atomicIntGet(&g_threadpool_isActive) != 0) {
    job = sn_job_dequeue();          // sleeps while the queue is empty
    if (job) { sn_job_execute(job); }   // calls job->func, then destroys it
}
```

Consequences:
- **Idle workers sleep.** `sn_job_dequeue` locks the job-queue mutex and, while the queue is empty and the pool is active, waits on `g_threadpool_workCond` (`sn_threadpool_waitForWork`). `sn_job_schedule` signals it (`sn_threadpool_notifyWork`) after enqueueing; `sn_threadpool_halt` broadcasts it. A worker woken by a halt gets `NULL` and exits. The wait is in a loop, so spurious wakeups are harmless.
- The condition is owned by the pool (created in `sn_threadpool_init`, freed in `sn_threadpool_shutDown`) but waited on with the **job system's** queue mutex, which guards the predicate. To avoid a lost wakeup, `sn_job_halt` clears the flag while holding that mutex.
- A worker re-checks `g_threadpool_isActive` only between jobs; a running job is never interrupted. A job may itself call `sn_job_halt()` (the example does).
- `g_threadpool_isActive` is an `snAtomicInt`, safe to read from any thread.
- The mutexes (`snMutex`) and worker records are allocated from the pool allocator passed in `snThreadInitParams.malloc`. That allocator must be set up by `sn_threadpool_init` before `sn_thread_mutexNew` works, so the mutex API is only usable after pool init (`SN_ASSERT(g_threadpool_malloc != NULL)`).
- `sn_threadpool_shutDown` clears the active flag and broadcasts before waiting on threads, so it no longer blocks forever on a pool that was never halted. That is only a fallback: it does not hold the job-queue mutex, so a worker could still miss the wakeup. `sn_job_shutDown` halts under the mutex and joins first, which is the race-free path.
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

### Atomic integer

```c
typedef struct snAtomicInt { snInt32 value; } snAtomicInt;

snInt32 sn_thread_atomicIntGet(snAtomicInt *atomic);
snInt32 sn_thread_atomicIntSet(snAtomicInt *atomic, snInt32 value);
snInt32 sn_thread_atomicIntAdd(snAtomicInt *atomic, snInt32 delta);
```

A plain value type, unlike mutex and condition: no allocation, no free, and usable before the pool or PAL is initialized (the frontend's break flag relies on this). Zero-initialize it (`= {0}`) and touch it only through these functions. They wrap `SDL_GetAtomicInt`, `SDL_SetAtomicInt` and `SDL_AddAtomicInt` by casting to `SDL_AtomicInt`, which is safe because a static assert checks that both structs have the same size and layout. `Set` returns the previous value, `Add` returns the value before the addition. Sequentially consistent.

### Condition

```c
typedef struct snCondition snCondition;

snError sn_thread_conditionNew(snCondition **condition);
void    sn_thread_conditionFree(snCondition *condition);
void    sn_thread_conditionWait(snCondition *condition, snMutex *mutex);
void    sn_thread_conditionSignal(snCondition *condition);
void    sn_thread_conditionBroadcast(snCondition *condition);
```

| Function | Notes |
|----------|-------|
| `sn_thread_conditionNew` | Allocates (pool allocator) and creates an `SDL_Condition`. Errors: allocator error, or `SN_ERR_PAL_THREAD_COND_INIT` (SDL failure; the block is freed). Like the mutex API, usable only after `sn_threadpool_init`. |
| `sn_thread_conditionFree` | `NULL`-tolerant. No thread may be waiting. |
| `sn_thread_conditionWait` | The caller must hold `mutex`. Atomically unlocks it, sleeps, relocks it before returning. Always call it in a loop that rechecks the predicate. |
| `sn_thread_conditionSignal` | Wakes one waiter, if any. A signal with no waiter is lost: the condition keeps no state. |
| `sn_thread_conditionBroadcast` | Wakes all waiters. |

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
void    sn_threadpool_waitForWork(snMutex *queueMutex);
void    sn_threadpool_notifyWork(void);
void    sn_threadpool_join(void);
void    sn_threadpool_shutDown(void);
```

| Function | Behavior |
|----------|----------|
| `sn_threadpool_init` | Allocates one zeroed `snWorkerThread` per worker; no threads are created. Asserts non-NULL params/allocator, `num_workers > 0`, PAL initialized. Error `SN_ERR_PAL_THREAD_INIT` if `num_workers > SN_THREAD_MAX_WORKERS`; allocator error otherwise. |
| `sn_threadpool_start` | Sets active, creates threads named `worker-<n>`. Error `SN_ERR_PAL_THREAD_INIT`. |
| `sn_threadpool_hasHalted` | Active flag is 0. |
| `sn_threadpool_halt` | Logs a warning, clears the active flag and broadcasts the work condition. Sleeping workers wake and exit; running ones exit after their current job. Does not wait. Hold the job-queue mutex when calling it (`sn_job_halt` does). |
| `sn_threadpool_waitForWork` | Waits on the pool work condition. The caller must hold `queueMutex` and recheck its predicate in a loop. |
| `sn_threadpool_notifyWork` | Signals one worker waiting for work. Call after enqueueing a job. |
| `sn_threadpool_join` | `SDL_WaitThread` on every worker, then NULLs the thread handle. Blocks until all workers exit, so call after `halt`. |
| `sn_threadpool_shutDown` | Stops the pool (clears the flag, broadcasts), waits for any still-unjoined thread, frees the worker records and the work condition, zeroes all globals. |

Declared in the header but not implemented: spin lock (`apSpinLock`, commented out with `FIXME`).

Thread-safety: the pool API itself is for the owning (main) thread.
