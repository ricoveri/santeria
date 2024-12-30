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

#ifndef AP_PREREQS_H
#define AP_PREREQS_H

// Include the configuration file
#include "aperture/config.h"

/* Finds current compiler */
#if defined(__clang__)
#define APERTURE_COMPILER_CLANG
#endif

/* Checks if the compiler is Clang */
#ifndef APERTURE_COMPILER_CLANG
#error "This project requires Clang compiler"
#endif

/* Finds the current platform */
#if defined(__WIN32__) || defined(_WIN32)
#define APERTURE_PLATFORM_WINDOWS
#elif defined(__linux__)
#define APERTURE_PLATFORM_LINUX
// #elif defined(__APPLE_CC__)
// #define APERTURE_PLATFORM_APPLE
#else
#pragma error "Unknown platform/OS!"
#endif

//////////////////////////////////////////////
// Compiler helpers
//////////////////////////////////////////////
#ifdef APERTURE_COMPILER_CLANG
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define APERTURE_PRAGMA_TO_STR(x) _Pragma(#x)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define APERTURE_CLANG_SUPPRESS_WARNING_PUSH _Pragma("clang diagnostic push")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define APERTURE_CLANG_SUPPRESS_WARNING(w) \
    APERTURE_PRAGMA_TO_STR(clang diagnostic ignored w)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define APERTURE_CLANG_SUPPRESS_WARNING_POP _Pragma("clang diagnostic pop")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH(w) \
    APERTURE_CLANG_SUPPRESS_WARNING_PUSH APERTURE_CLANG_SUPPRESS_WARNING(w)
#else  // APERTURE_CLANG
#define APERTURE_CLANG_SUPPRESS_WARNING_PUSH
#define APERTURE_CLANG_SUPPRESS_WARNING(w)
#define APERTURE_CLANG_SUPPRESS_WARNING_POP
#define APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH(w)
#endif  // APERTURE_CLANG

/**
 * @def AP_ASSERT(x)
 * @brief A macro that wraps the standard assert function.
 *
 * This macro is used to perform assertions in the code. If the expression
 * `x` evaluates to false, the program will terminate and print an error
 * message.
 *
 * @param x The expression to be evaluated.
 */
#include <assert.h>
#define AP_ASSERT(x) assert(x)

// Include all basic types
#include "aperture/types.h"

// Predeclarations
// ---------------------------------------------------------

// Collections
typedef struct apHashMap apHashMap;
typedef struct apHashMapIterator apHashMapIterator;
typedef struct apQueue apQueue;

// CVar
typedef struct apCVar apCVar;

// Memory
typedef struct apMemoryAllocator apMemoryAllocator;

// PAL
typedef struct apGfxCtx apGfxCtx;

// File
typedef struct apFileBuffer apFileBuffer;

#endif  // AP_PREREQS_H
