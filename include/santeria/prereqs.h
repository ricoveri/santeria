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

#ifndef SN_PREREQS_H
#define SN_PREREQS_H

// Include the configuration file
#include "santeria/config.h"

// NULL, size_t, ptrdiff_t
#include <stddef.h>

//////////////////////////////////////////////
// Compiler helpers
//////////////////////////////////////////////
#ifdef SANTERIA_COMPILER_CLANG
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define SANTERIA_PRAGMA_TO_STR(x) _Pragma(#x)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define SANTERIA_CLANG_SUPPRESS_WARNING_PUSH _Pragma("clang diagnostic push")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define SANTERIA_CLANG_SUPPRESS_WARNING(w) \
    SANTERIA_PRAGMA_TO_STR(clang diagnostic ignored w)
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define SANTERIA_CLANG_SUPPRESS_WARNING_POP _Pragma("clang diagnostic pop")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define SANTERIA_CLANG_SUPPRESS_WARNING_WITH_PUSH(w) \
    SANTERIA_CLANG_SUPPRESS_WARNING_PUSH SANTERIA_CLANG_SUPPRESS_WARNING(w)
#else  // SANTERIA_COMPILER_CLANG
#define SANTERIA_CLANG_SUPPRESS_WARNING_PUSH
#define SANTERIA_CLANG_SUPPRESS_WARNING(w)
#define SANTERIA_CLANG_SUPPRESS_WARNING_POP
#define SANTERIA_CLANG_SUPPRESS_WARNING_WITH_PUSH(w)
#endif  // SANTERIA_COMPILER_CLANG

/**
 * @def SN_ASSERT(x)
 * @brief A macro that wraps the standard assert function.
 *
 * This macro is used to perform assertions in the code. If the expression
 * `x` evaluates to false, the program will terminate and print an error
 * message.
 *
 * @param x The expression to be evaluated.
 */
#include <assert.h>
#define SN_ASSERT(x) assert(x)

/**
 * @def SN_STATIC_ASSERT(cond, msg)
 * @brief A compile-time assertion.
 *
 * Fails the build with `msg` when the constant expression `cond` is false.
 * Unlike SN_ASSERT, it costs nothing at runtime and is not affected by
 * `NDEBUG`. Usable wherever a declaration is allowed, including file scope.
 *
 * @param cond A constant expression (e.g. built from `sizeof` or `offsetof`).
 * @param msg A string literal shown when the assertion fails.
 */
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define SN_STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)

// Include all basic types
#include "santeria/types.h"

// Predeclarations
// ---------------------------------------------------------

// Collections
typedef struct snHashMap snHashMap;
typedef struct snHashMapIterator snHashMapIterator;
typedef struct snQueue snQueue;

// CVar
typedef struct apCVar apCVar;

// Memory
typedef struct snMemoryAllocator snMemoryAllocator;

// PAL
typedef struct snPALGraphicsContext snPALGraphicsContext;

// File
typedef struct snFileBuffer snFileBuffer;

#endif  // SN_PREREQS_H
