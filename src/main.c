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
 * Main entry point (all other platforms)
 */

// clang-format off
#include "aperture/frontend.h"
// clang-format on

/**
 * @brief Entry point of the application.
 *
 * This function is the main entry point of the application. It takes
 * command-line arguments and initializes the program.
 *
 * @param argc The number of command-line arguments.
 * @param argv An array of strings representing the command-line arguments.
 * @return int Exit status of the application.
 */
int main(int argc, char *argv[]) {
    // call the main entry point and take it from there
    return ap_fe_main(argc, argv);
}
