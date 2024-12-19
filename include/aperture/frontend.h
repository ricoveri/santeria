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
 * frontend.h
 * ---------------
 * Frontend entry point (where everything starts and ends)
 */

#ifndef AP_FRONTEND_H
#define AP_FRONTEND_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/types.h"
#include "aperture/error.h"
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "aperture/pal/pal.h"
#include "aperture/cvar/cvar.h"
// clang-format on

/**
 * @brief Entry point for the Aperture engine.
 *
 * This function serves as the main entry point for the Aperture engine.
 *
 * @param argc The number of command-line arguments.
 * @param argv An array of command-line arguments.
 * @return An apError code indicating the success or failure of the operation.
 */
apError ap_fe_main(int argc, char *argv[]);

#endif  // AP_FRONTEND_H
