# Things in play:

- PAL
- Thread API
- Job API

## Thing(s) to do:

- Implement a debug-only total allocation counter in apMemoryAllocator

## Potential critical sections / data races:

### The PAL memory allocator, which is being used by at least:

- PAL itself
- The Job API
- The thread library
  - Worker thread(s), and this is when data race potentially happens

### The job queue, shared between

- The Job API
- The thread API
  - Worker threads

## Global variables

- The PAL API init flag?

## What to do about these critical sections

- Implement the first sync primitive as part of the thread library: apMutex
- We'll use apMutex to isolate the critical sections previously identified
- The performance penalty does not matter at the moment, mutexes are the safest sync primitives
