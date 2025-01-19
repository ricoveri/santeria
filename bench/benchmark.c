/*
 * Santería - A game engine in C
 * (c) 2024+ Alejandro Ricoveri

 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

/*
 * benchmark.c
 * ---------------
 * benchmarking functions
 */

#include "benchmark.h"

// ---------------------------------------------------------
// NOLINTNEXTLINE(readability-identifier-length)
void bench_run(bench_fn fn, const char *name) {
    snUInt64 min = 0;
    snUInt64 max = 0;
    snUInt64 avg = 0;
    snUInt64 sum = 0;

    for (int i = 0; i < BENCH_ITERATIONS; ++i) {
        // NOLINTNEXTLINE(readability-identifier-length)
        snUInt64 dt;
        snUInt64 t_start;
        snUInt64 t_end;

        // Run the benchmark
        t_start = sn_time_getTicksNS();
        fn();
        t_end = sn_time_getTicksNS();

        // Calculate the time it took to run the benchmark
        dt = t_end - t_start;

        if (i == 0) {
            min = dt;
            max = dt;
        } else {
            if (dt < min) {
                min = dt;
            }
            if (dt > max) {
                max = dt;
            }
        }

        sum += dt;
    }

    avg = sum / BENCH_ITERATIONS;

#ifdef SANTERIA_PLATFORM_WINDOWS
    printf("%s: min=%llu ns, max=%llu ns, avg=%llu ns\n", name, min, max, avg);
#else
    printf("%s: min=%lu ns, max=%lu ns, avg=%lu ns\n", name, min, max, avg);
#endif
}
