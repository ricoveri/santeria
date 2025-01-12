/*
 * Aperture - A simple game engine in C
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
 * benchmark.h
 * ---------------
 * benchmarking functions and macros
 */

#ifndef BENCH_BENCHMARK_H
#define BENCH_BENCHMARK_H

#include <stdio.h>

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/pal/pal_time.h"
// clang-format on

#define BENCH_ITERATIONS 100000000  // 100 million
#define BENCH_STR(s) #s

// NOLINTNEXTLINE(readability-identifier-length)

#define BENCH_RUN(fn) BENCH_RUN_EX(setUp, tearDown, fn)

/**
 * @brief Macro to run a benchmark with setup and teardown functions.
 *
 * This macro executes a benchmark function `fn` with the provided setup and
 * teardown functions. The setup function `setup_fn` is called before the
 * benchmark function, and the teardown function `teardown_fn` is called after
 * the benchmark function.
 *
 * @param setup_fn The function to be called before the benchmark function.
 * @param teardown_fn The function to be called after the benchmark function.
 * @param fn The benchmark function to be executed.
 */
#define BENCH_RUN_EX(setup_fn, teardown_fn, fn)       \
    printf("Benchmark: %s\n", BENCH_STR(fn));         \
    printf("Iterations: %d\n", BENCH_ITERATIONS);     \
    printf("setting up...\n");                        \
    setup_fn();                                       \
    printf("Running benchmark...\n");                 \
    printf("--------------------------------\n");     \
    bench_run(fn, BENCH_STR(fn));                     \
    printf("--------------------------------\n");     \
    printf("Benchmark finished. Tearing down ...\n"); \
    teardown_fn();                                    \
    printf("DONE\n\n");

/**
 * @typedef bench_fn
 * @brief A function pointer type for benchmark functions.
 *
 * This type defines a function pointer that points to a function
 * taking no arguments and returning void. It is used to represent
 * benchmark functions in the application.
 */
typedef void (*bench_fn)(void);

// NOLINTNEXTLINE(readability-identifier-length)
void bench_run(bench_fn fn, const char *name);

#endif  // BENCH_BENCHMARK_H
