#ifndef Aperture_Config_H
#define Aperture_Config_H

/* Finds current compiler */
#if defined(__clang__)
#define APERTURE_COMPILER_CLANG
#elif defined(_MSC_VER)
#define APERTURE_COMPILER_MSVC
#else
#pragma error "No known compiler. Abort! Abort!"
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

#endif // Aperture_Config_H
