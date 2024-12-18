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
 * main.c
 * ---------------
 * Main entry point (Windows)
 */

#include <windows.h>

// clang-format off
#include "aperture/frontend.h"
// clang-format on

/**
 * @brief Retrieves the command line arguments for the application.
 *
 * This function populates the provided argc and argv parameters with the
 * command line arguments passed to the application. It is intended to be
 * used in the Windows environment where the WinMain function does not
 * directly provide argc and argv.
 *
 * @param argc Pointer to an integer that will be set to the number of
 * command line arguments.
 * @param argv Pointer to an array of strings that will be set to the
 * command line arguments.
 */
static void WinMain_get_argv(int* argc, char*** argv) {
    // Parse the command line into arguments
    LPWSTR* wide_argv = CommandLineToArgvW(GetCommandLineW(), argc);

    // Convert the wide string arguments to UTF-8
    *argv = (char**)malloc((*argc) * sizeof(char*));

    for (int i = 0; i < *argc; i++) {
        int size_needed = WideCharToMultiByte(CP_UTF8, 0, wide_argv[i], -1,
                                              NULL, 0, NULL, NULL);
        (*argv)[i] = (char*)malloc(size_needed);
        WideCharToMultiByte(CP_UTF8, 0, wide_argv[i], -1, (*argv)[i],
                            size_needed, NULL, NULL);
    }

    // Free the wide string arguments
    LocalFree(wide_argv);
}

/**
 * @brief Frees the memory allocated for the command-line arguments.
 *
 * This function releases the memory allocated for the array of command-line
 * arguments passed to the program. It should be called to avoid memory leaks
 * after the arguments are no longer needed.
 *
 * @param argc The number of command-line arguments.
 * @param argv The array of command-line arguments.
 */
static void WinMain_free_argv(int argc, char** argv) {
    for (int i = 0; i < argc; i++) {
        if (argv[i]) {
            free(argv[i]);
        }
    }
    free(argv);
}

// NOLINTBEGIN(misc-unused-parameters, bugprone-easily-swappable-parameters
// readability-inconsistent-declaration-parameter-name)
APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wunused-parameter")
/**
 * @brief The entry point for Windows
 *
 * It is basically a wrapper around the engine main entry point @ ap_fe_main
 *
 * @param hInstance A handle to the current instance of the application.
 * @param hPrevInstance A handle to the previous instance of the application.
 * This parameter is always NULL.
 * @param lpCmdLine The command line for the application, excluding the program
 * name.
 * @param nShowCmd Controls how the window is to be shown.
 *
 * @return If the function succeeds, it should return zero. If the function
 * fails, it should return a non-zero value.
 */
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                   LPSTR lpCmdLine, int nShowCmd) {
    int argc = 0;
    char** argv = NULL;

    // Get the command line arguments from the WinMain function
    WinMain_get_argv(&argc, &argv);

    // call the main entry point and take it from there
    apError err = ap_fe_main(argc, argv);

    // free the allocated memory for the arguments
    // see: WinMain_get_argv
    WinMain_free_argv(argc, argv);

    // return the error code
    return err;
}
APERTURE_CLANG_SUPPRESS_WARNING_POP
// NOLINTEND(misc-unused-parameters, bugprone-easily-swappable-parameters,
// readability-inconsistent-declaration-parameter-name)
