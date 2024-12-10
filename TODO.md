## TODOs

- All `init` function should take one `params` structure as an argument
- All subsystems must not share globals, no good (I'm looking at you pal_gfx)
  - This will help isolate things a bit
- cl_queue: memory allocator can be part of a queue and not provided with every single API call :/

--- WRITE THIS ON THE README AS WELL

- all global variables that are potentially shared between threads must be prefixed with gx\_
- all global variables that are mutexes must be prefix with gmx\_
- all functions that are thread-safe must be prefixed with apx\_
