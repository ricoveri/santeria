#ifndef APERTURE_H
#define APERTURE_H

// FIXME: doc me
// FIXME: implement me

/* Finds current compiler */
#if defined(__clang__)
#define APERTURE_COMPILER_CLANG
#endif

/* Checks if the compiler is Clang */
#ifndef APERTURE_COMPILER_CLANG
#pragma error "This project requires Clang compiler"
#endif

/* Finds the current platform */
#if defined(__WIN32__) || defined(_WIN32)
#define APERTURE_PLATFORM_WIN32
#elif defined(__APPLE_CC__)
#define APERTURE_PLATFORM_APPLE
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

// FIXME: replace me with actual code when the time comes
void aperture_hello(void);

#endif  // APERTURE_H
