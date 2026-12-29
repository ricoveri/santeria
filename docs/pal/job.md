# PAL: job system

A FIFO queue of function-pointer jobs drained by the [worker thread pool](thread.md).

Header: `santeria/pal/pal_job.h` · Source: `src/pal/pal_job.c`
Depends on: [Collections](../Collections.md) (`snQueue`), [thread](thread.md) (mutex + pool), [Memory](../Memory.md).

## Concepts

```mermaid
sequenceDiagram
    participant Main
    participant Queue as snQueue + mutex
    participant W as worker threads
    Main->>Queue: sn_job_schedule (malloc snJob, enqueue)
    Main->>W: sn_job_start (starts pool if halted)
    loop while active
        W->>Queue: sn_job_dequeue (lock, sleep while empty, dequeue, unlock)
        W->>W: job->func(&snJobContext)
        W->>W: sn_job_destroy(job)
    end
    Main->>W: sn_job_halt
    Main->>W: sn_job_join
    Main->>Queue: sn_job_shutDown
```

- Jobs can be scheduled **before or after** `sn_job_start`; before start they just wait in the queue.
- Execution order is FIFO *dequeue* order, but with several workers completion order is undefined.
- A job is `void func(snJobContext *)`. `data` is an opaque pointer: the system never copies or frees it, so it must outlive the job.
- `sn_job_waitFor` waits for particular job IDs. `sn_job_join` only waits for the **worker threads to exit**, which happens after `sn_job_halt`. There are no futures or declared dependencies.

## Implementation

```c
static snQueue *g_job_queue;           // jobs, protected by the mutex
static snMutex *g_jobqueue_mutex;
static snMemoryAllocator *g_job_malloc;
static snBool g_job_init;
```

- `sn_job_init` stores the job allocator, calls `sn_threadpool_init` (with `threadpool_malloc`), creates the queue mutex (from the threadpool allocator) and the queue (from the job allocator). No threads run yet.
- `sn_job_schedule` mallocs an `snJob`, copies the name with `snprintf` (truncated to `SN_JOB_NAME_MAX_LEN` = 32 including NUL), then enqueues under the mutex and, after unlocking, signals one sleeping worker (`sn_threadpool_notifyWork`). On failure the job is freed.
- `sn_job_dequeue` is public because workers (in `pal_thread.c`) call it. It **blocks**: while the queue is empty and the pool is active the worker sleeps on the pool's work condition (waited on with the queue mutex, predicate rechecked in a loop). It returns `NULL` only when woken by a halt.
- `snJobContext.job_name` points into the `snJob` and is valid only during the call: the job is freed right after `func` returns.
- `sn_job_shutDown`: first halts the workers (clearing the flag under the queue mutex, so sleeping workers cannot miss the wakeup) and joins them; then frees the mutex, calls `sn_threadpool_shutDown`, dequeues and frees every pending job and destroys the queue. Workers are gone before the mutex is freed, so none can touch freed memory. No prior `sn_job_halt` / `sn_job_join` is required, and it is safe if the workers were never started or init failed. Jobs that were never run are discarded silently.
- Job ids are caller-chosen `snUInt16`s; uniqueness is not checked.
- Every public call asserts `g_job_init`, the queue, allocator, mutex and PAL init.

Sizing: the frontend uses `sn_cpu_getNumCores()` workers (see [Frontend](../Frontend.md)); the pool max is 32.

Known limits: `snQueue` counts are 16-bit (65535 pending jobs max); the enqueue path in `snQueue` does not check allocation failure.

## Waiting for jobs

```c
sn_job_waitFor(3, 1, 2, 7);   // count, then that many IDs
```

It returns when no job with any of the IDs is queued or running. The job system counts both per ID (two `snUInt16` arrays, 256 KB, under the queue mutex) and broadcasts one condition when a job finishes and when the pool halts.

The calling thread sleeps until then. A job cannot wait for other jobs.

| Result | When |
|--------|------|
| `SN_OK` | All finished. Also for `count == 0` and for IDs never scheduled |
| `SN_ERR_PAL_JOB_WAIT` | An awaited job is queued and the pool is halted or not started |
| `SN_ERR_PAL_JOB_WAIT_IN_JOB` | Called from a job |

Limits:

- `count` must match the number of IDs. The compiler cannot check it.
- Rescheduling an awaited ID during the wait extends it.
- Do not call `sn_job_shutDown` while a thread is waiting.

## API reference

```c
typedef void (*snJobFunc)(struct snJobContext *);
typedef snUInt16 snJobID;

typedef struct snJob {
    snJobID id;
    char name[SN_JOB_NAME_MAX_LEN];
    snJobFunc func;
    void *data;
} snJob;

typedef struct snJobContext {      // passed to the job function
    snJobID job_id;
    char *job_name;
    void *data;
} snJobContext;

typedef struct snJobScheduleParams {
    snJobFunc func;
    snJobID id;
    char *name;     // must be non-NULL
    void *data;
} snJobScheduleParams;

typedef struct snJobInitParams {
    snUInt8 num_workers;
    snMemoryAllocator *job_malloc;
    snMemoryAllocator *threadpool_malloc;
} snJobInitParams;
```

| Function | Behavior |
|----------|----------|
| `snError sn_job_init(snJobInitParams *params)` | Initializes pool, mutex and queue. Asserts allocators non-NULL, `num_workers > 0`, PAL init. Errors: `SN_ERR_PAL_THREAD_INIT` (too many workers), mutex errors, `SN_ERR_CL_QUEUE_NEW`. On a partial failure earlier steps are not rolled back and `g_job_init` stays false. |
| `snBool sn_job_wasInit(void)` | Init flag. |
| `snError sn_job_schedule(snJobScheduleParams *params)` | Enqueue a job. Thread-safe against workers. |
| `snError sn_job_start(void)` | Starts the pool if it is halted (`SN_ERR_PAL_THREAD_INIT` on failure). No-op if already running. |
| `snJob *sn_job_dequeue(void)` | Pop next job, sleeping while the queue is empty; `NULL` only after a halt. Used by workers; the caller owns the job and must `sn_job_destroy` it. |
| `void sn_job_destroy(snJob *job)` | Free a job from the job allocator. |
| `snError sn_job_waitFor(size_t count, ...)` | Wait for the jobs with these IDs; see [Waiting for jobs](#waiting-for-jobs). |
| `void sn_job_halt(void)` | Tell workers to stop after their current job and wake sleeping ones (`sn_threadpool_halt`, called under the queue mutex to avoid a lost wakeup). Callable from inside a job. |
| `void sn_job_join(void)` | Block until all worker threads exit. Call after `sn_job_halt` (or from the thread while a job will halt). |
| `void sn_job_shutDown(void)` | Tear down; see above. Halts and joins the workers itself, so it never hangs and is safe from any state. |

## Usage

From `examples/ex_job_basic.c`:

```c
sn_pal_init(&(snPALInitParams){.core_allocator = a, .gfx_allocator = a});
sn_job_init(&(snJobInitParams){.num_workers = 4, .job_malloc = ja, .threadpool_malloc = ta});

sn_job_schedule(&(snJobScheduleParams){.func = my_job, .id = 1, .name = "job1", .data = msg});
sn_job_start();

/* ... my_job (or the main thread) eventually calls sn_job_halt() ... */
sn_job_join();
sn_job_shutDown();
sn_pal_shutDown();
```

Build and run: `build/examples/ex_job_basic`. Tests: `test/t_job_basic.c` (mostly commented out), `test/t_job_wake.c` (idle workers wake on schedule and on halt), `test/t_job_wait.c` (waiting for jobs).
