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
 * cvar_args.c
 * ---------------
 * Configuration variables (argument parsing)
 */

#include <stdio.h>

// clang-format off
#include "aperture/cvar/cvar_args.h"
// clang-format on

// Portable command-line argument parser for C programs
// https://github.com/eriknyquist/parse_args
APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wsign-compare")
#include "parse_args.h"
APERTURE_CLANG_SUPPRESS_WARNING_POP

// ---------------------------------------------------------
apError ap_cvar_parseArgs(int argc, char **argv, apConfigOptions *options) {
    // sanity checks
    AP_ASSERT(argv != NULL);
    AP_ASSERT(options != NULL);

    // Initialize options and set default values
    options->config_file = NULL;
    options->help = false;

    // Arguments definition
    // This is how we define the arguments that we are going to parse
    // see: parse_args.h
    // see: github.com/eriknyquist/parse_args
    args_option_t cvar_options[] = {
        ARGS_FLAG("-h", "--help", &options->help),  // help flag
        ARGS_OPTION("-c", "--config", ARGTYPE_STRING,
                    &options->config_file),  // config file
        ARGS_END_OF_OPTIONS};

    // Parse all arguments and convert to target types
    if (parse_arguments(argc, argv, cvar_options) < 0) {
        if (options->config_file) {
            options->config_file = NULL;
        }
        options->help = true;  // set help flag
        AP_RETURN_ERR(AP_ERR_CVAR_PARSE_ARGS,
                      "cvar: error parsing arguments: %s ",
                      parse_arguments_error_string());
    }

    return AP_OK;
}
