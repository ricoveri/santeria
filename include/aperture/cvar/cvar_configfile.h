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
 * cvar_configfile.h
 * ---------------
 * Configuration variables (configuration file parsing)
 */

#ifndef AP_CVAR_CFGFILE_H
#define AP_CVAR_CFGFILE_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
// clang-format on

/**
 * @brief Sets configuration variables from a specified configuration file.
 *
 * This function reads the given configuration file and sets the corresponding
 * configuration variables based on the file's contents.
 *
 * @param config_file The path to the configuration file.
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_cvar_setFromConfigFile(const char *config_file);

#endif  // AP_CVAR_CFGFILE_H
