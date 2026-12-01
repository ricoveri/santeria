# Known bugs

Defects found while writing the reference in [docs/](docs/README.md). All were found by reading the code; none has been reproduced by a test yet. Line numbers refer to the code at the time of writing.

## Collections: hash map

### KB-001: `sn_cl_hmapUpsert` adds a duplicate instead of updating

- **Where:** `src/collection/cl_hashmap.c:239`
- **Problem:** while walking a bucket chain, the loop `while (node->next != NULL)` compares hashes only for nodes that have a successor. The last node of a chain is never compared. Upserting a key that is the only or last node of its bucket therefore appends a second node with the same hash.
- **Effect:** `sn_cl_hmapGet` walks from the head and returns the older value. `sn_cl_hmapRemove` removes only one of the two nodes. Re-registering a CVar with an existing name leaves the first registration in effect and leaks the second block.
- **Contract broken:** the header documents the function as "Inserts/updates".
- **Fix direction:** compare the hash of every node, including the last, before appending.

### KB-002: `sn_cl_hmapGetSize` returns the requested capacity

- **Where:** `src/collection/cl_hashmap.c:344`
- **Problem:** it returns `original_size`, the size passed to `sn_cl_hmapNew`. The map does not keep an entry count.
- **Contract broken:** the header says it returns "the number of elements currently stored".
- **Why tests pass:** `test/t_cl_hashmap.c` compares the result with the creation size.
- **Fix direction:** either track an entry count (increment on insert, decrement on remove) or change the header comment and name to say capacity.

## Math

### KB-003: `sn_math_getClosestPrime` does not return the closest prime

- **Where:** `src/math/math_numbers.c:35`
- **Problem:** the function always starts from `n + 1` (even `n`) or `n + 2` (odd `n`), so it returns the next prime strictly greater than `n`. For example 128 gives 131, and a prime input such as 3 gives 5. The header promises the closest prime, preferring the smaller one on a tie.
- **Related:** the `n < 0` branch at line 37 is dead code, because `n` is unsigned.
- **Impact:** low. The only caller is the hash map bucket sizing, which works with any prime.
- **Fix direction:** either implement the documented behavior or correct the header comment and drop the dead branch.

## PAL: thread pool and job system

### KB-004: `sn_threadpool_shutDown` hangs unless the pool was halted first

- **Where:** `src/pal/pal_thread.c:307`, called from `src/pal/pal_job.c:162` (`sn_job_shutDown`)
- **Problem:** shutdown calls `SDL_WaitThread` on every worker but does not clear `g_threadpool_isActive` beforehand. Workers loop on that flag, so they never exit and the wait blocks forever.
- **Related:** `sn_job_shutDown` frees the job queue mutex (`pal_job.c:167`) before the workers are waited on. A worker that is still running would use a freed mutex.
- **Impact today:** none in practice. The frontend and the examples always call `sn_job_halt` and `sn_job_join` first.
- **Fix direction:** clear the active flag and join the workers before freeing the mutex and queue.

### KB-005: `g_threadpool_isActive` is a data race

- **Where:** `src/pal/pal_thread.c:72` (declaration), read at line 161 by worker threads, written at lines 278, 286, 303 and 330 by the owning thread
- **Problem:** a plain `snBool` is shared between threads with no atomics or lock. This is a data race under the C memory model. `SANTERIA_CLANG_ENABLE_SANITIZER_THREAD` is likely to report it.
- **Fix direction:** make it `_Atomic` (the build already checks for C11 atomics via `SN_HAS_C11_ATOMIC`).

### KB-006: idle workers busy-spin

- **Where:** `src/pal/pal_thread.c:161`
- **Problem:** when the job queue is empty, each worker loops on `sn_job_dequeue`, which takes and releases the queue mutex on every iteration. There is no sleep and no condition variable. Each worker keeps one core fully busy while the pool is running.
- **Type:** design flaw rather than incorrect behavior.
- **Fix direction:** block workers on a condition variable (or semaphore) that `sn_job_schedule` signals and `halt` broadcasts.
