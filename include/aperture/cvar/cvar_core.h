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
 * cvar_core.h
 * ---------------
 * Configuration variables (core functionality)
 */

#ifndef AP_CVAR_CORE_H
#define AP_CVAR_CORE_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/memory/memory.h"
#include "aperture/log.h"
#include "aperture/types.h"
// clang-format on

// FIXME: doc me

#define AP_CVAR_MAX_NAME_LEN 64
#define AP_CVAR_MAP_SIZE 128
#define AP_CVAR_MAX_STR_SIZE 64

typedef apInt32 apConfigVariableInt;
typedef apFloat32 apConfigVariableFloat;
typedef char apConfigVariableString[AP_CVAR_MAX_STR_SIZE];

typedef struct apConfigInitParams {
    apMemoryAllocator *mem_allocator;  // memory allocator
    char *argv;                        // command line arguments
    int argc;                          // number of command line arguments
    apBool parse_cmd_line;             // parse command line arguments
    apBool setup_defaults;             // setup default values
    char *config_file;                 // configuration file
} apConfigInitParams;

typedef enum apConfigVariableType {
    AP_CVAR_INT = 0,
    AP_CVAR_FLOAT,
    AP_CVAR_STRING,
    AP_CVAR_BOOL
} apConfigVariableType;

typedef struct apConfigVariableRegisterParams {
    const char *name;           // name of the cvar
    const char *info;           // information about the cvar
    apConfigVariableType type;  // type of the cvar
    apUInt32 flags;             // flags
    void *value;                // value of the cvar
} apConfigVariableRegisterParams;

#define AP_CVAR_READONLY 0x01
#define AP_CVAR_ARCHIVE 0x02

apError ap_cvar_init(apConfigInitParams *params);
void ap_cvar_shutDown(void);

// register a cvar
apError ap_cvar_register(apConfigVariableRegisterParams *params);
apBool ap_cvar_exists(const char *name);

// set a cvar (int)
apError ap_cvar_setInt(const char *name, apInt32 value);
// set a cvar (float)
apError ap_cvar_setFloat(const char *name, apFloat32 value);
// set a cvar (string)
apError ap_cvar_setString(const char *name, const char *value);
// set a cvar (bool)
apError ap_cvar_setBool(const char *name, apBool value);

// get a cvar (int)
apError ap_cvar_getInt(const char *name, apInt32 *value);
// get a cvar (float)
apError ap_cvar_getFloat(const char *name, apFloat32 *value);
// get a cvar (string)
apError ap_cvar_getString(const char *name, apConfigVariableString value);
// get a cvar (bool)
apError ap_cvar_getBool(const char *name, apBool *value);

#endif  // AP_CVAR_CORE_H
