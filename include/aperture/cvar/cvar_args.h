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
 * cvar_args.h
 * ---------------
 * Configuration variables (argument parsing)
 */

#ifndef AP_CVAR_ARGS_H
#define AP_CVAR_ARGS_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/log.h"
// clang-format on

/**
 * @struct apConfigOptions
 * @brief A structure to hold configuration options for the application.
 */
typedef struct apConfigOptions {
    char *config_file;  // configuration file
    apBool help;        // help flag
} apConfigOptions;

/**
 * @brief Parses command-line arguments and populates the configuration options.
 *
 * This function takes the command-line arguments and parses them to populate
 * the provided configuration options structure.
 *
 * @param argc The number of command-line arguments.
 * @param argv The array of command-line arguments.
 * @param options A pointer to the configuration options structure to be
 * populated.
 *
 * @return An error code indicating the success or failure of the parsing
 * operation.
 */
apError ap_cvar_parseArgs(int argc, char **argv, apConfigOptions *options);

#endif  // AP_CVAR_ARGS_H
