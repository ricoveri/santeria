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
 * cvar_core.c
 * ---------------
 * Configuration variables (internal functionality)
 */

#ifndef APERTURE_CVAR_INTERNAL_H
#define APERTURE_CVAR_INTERNAL_H

// clang-format off
#include "aperture/prereqs.h"
// clang-format on

/**
 * @brief Registers and sets the default values for all configuration variables.
 *
 * This function initializes all configuration variables to their default
 * values.
 */
void ap_cvar_setDefaults(void);

#endif  // APERTURE_CVAR_INTERNAL_H
