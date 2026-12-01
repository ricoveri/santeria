# PAL: CPU and time

Two one-call-each wrappers over SDL3. Both assert that PAL is initialized.

| Header | Source |
|--------|--------|
| `santeria/pal/pal_cpu.h` | `src/pal/pal_cpu.c` |
| `santeria/pal/pal_time.h` | `src/pal/pal_time.c` |

## CPU

```c
snUInt8 sn_cpu_getNumCores(void);
```
Returns `SDL_GetNumLogicalCPUCores()` (logical cores, so hyper-threads count). The result is truncated to `snUInt8` (max 255). Used to size the worker pool in the job system.

## Time

```c
snUInt64 sn_time_getTicks(void);     // milliseconds since SDL init (SDL_GetTicks)
snUInt64 sn_time_getTicksNS(void);   // nanoseconds, arbitrary epoch (SDL_GetTicksNS)
```
Both are monotonic. `sn_time_getTicks` counts from `SDL_Init` (i.e. from `sn_pal_init`). `sn_time_getTicksNS` is for measuring intervals only.
