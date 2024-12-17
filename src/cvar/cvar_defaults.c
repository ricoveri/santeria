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
 * cvar_defaults.c
 * ---------------
 * Configuration variables (core functionality)
 */

#include <stdio.h>

// clang-format off
#include "aperture/cvar/cvar.h"
#include "aperture/log.h"
#include "cvar_internal.h"
// clang-format on

// ---------------------------------------------------------
void ap_cvar_setDefaults(void) {
    AP_LOG_DEBUG("cvar: setting default values");
    // Basics
    // ---------------------------------------------------------

    // Engine version
    apConfigVariableString engine_version;
    (void)sprintf(engine_version, "%d.%d.%d-%s", AP_VER_MAJOR, AP_VER_MINOR,
                  AP_VERSION_PATCH, AP_VER_GIT_COMMIT_HASH);
    ap_cvar_register(&(apConfigVariableRegisterParams){
        .name = "core.version",
        .info = "Engine version",
        .type = AP_CVAR_STRING,
        .value = engine_version,
        .flags = AP_CVAR_READONLY,
    });

    AP_LOG_DEBUG("cvar: done setting default values");
}
