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
#include "aperture/collection/cl_hashmap.h"
// clang-format on

// cvar limits
#define AP_CVAR_MAX_NAME_LEN 64  // maximum length of a cvar name
#define AP_CVAR_MAP_SIZE 128     // maximum number of cvars
#define AP_CVAR_MAX_STR_SIZE 64  // maximum length of a cvar string

// cvar flags
#define AP_CVAR_NONE 0x00      // no flags
#define AP_CVAR_READONLY 0x01  // read-only cvar
#define AP_CVAR_ARCHIVE 0x02   // archive cvar (save to config file)

// Cvar useful macros
// -------------------

// Register a configuration variable (int)
// see: ap_cvar_register
#define AP_CVAR_REG_INT(cvar_name, cvar_info, cvar_value, cvar_flags) \
    ap_cvar_register(&(apConfigVariableRegisterParams){               \
        .name = (cvar_name),                                          \
        .info = (cvar_info),                                          \
        .type = AP_CVAR_TYPE_INT,                                     \
        .value.i = (cvar_value),                                      \
        .flags = (cvar_flags),                                        \
    })

// Register a configuration variable (float)
// see: ap_cvar_register
#define AP_CVAR_REG_FLT(cvar_name, cvar_info, cvar_value, cvar_flags) \
    ap_cvar_register(&(apConfigVariableRegisterParams){               \
        .name = (cvar_name),                                          \
        .info = (cvar_info),                                          \
        .type = AP_CVAR_TYPE_FLOAT,                                   \
        .flags = (cvar_flags),                                        \
        .value.f = (cvar_value),                                      \
    })

// Register a configuration variable (string)
// see: ap_cvar_register
#define AP_CVAR_REG_STR(cvar_name, cvar_info, cvar_value, cvar_flags) \
    ap_cvar_register(&(apConfigVariableRegisterParams){               \
        .name = (cvar_name),                                          \
        .info = (cvar_info),                                          \
        .type = AP_CVAR_TYPE_STRING,                                  \
        .flags = (cvar_flags),                                        \
        .value.s = (cvar_value),                                      \
    })

// Register a configuration variable (bool)
// see: ap_cvar_register
#define AP_CVAR_REG_BOOL(cvar_name, cvar_info, cvar_value, cvar_flags) \
    ap_cvar_register(&(apConfigVariableRegisterParams){                \
        .name = (cvar_name),                                           \
        .info = (cvar_info),                                           \
        .type = AP_CVAR_TYPE_BOOL,                                     \
        .flags = (cvar_flags),                                         \
        .value.b = (cvar_value),                                       \
    })

/**
 * @typedef apConfigVariableInt
 * @brief A type definition for a 64-bit integer configuration variable.
 */
typedef apInt64 apConfigVariableInt;

/**
 * @typedef apConfigVariableFloat
 * @brief A type definition for a 64-bit floating-point configuration variable.
 */
typedef apFloat64 apConfigVariableFloat;

/**
 * @typedef apConfigVariableString
 * @brief A type definition for a string configuration variable.
 */
typedef char apConfigVariableString[AP_CVAR_MAX_STR_SIZE];

/**
 * @brief Structure representing a configuration variable in the Aperture
 * project.
 */
typedef struct apConfigInitParams {
    apMemoryAllocator *mem_allocator;  // memory allocator
    char **argv;                       // command line arguments
    int argc;                          // number of command line arguments
    apBool parse_cmd_line;             // parse command line arguments
    apBool setup_defaults;             // setup default values
} apConfigInitParams;

/**
 * @brief Structure representing a configuration variable in the Aperture
 * project.
 */
typedef enum apConfigVariableType {
    AP_CVAR_TYPE_NONE = 0,  // DO NOT USE THIS VALUE!!
    AP_CVAR_TYPE_INT,
    AP_CVAR_TYPE_FLOAT,
    AP_CVAR_TYPE_STRING,
    AP_CVAR_TYPE_BOOL
} apConfigVariableType;

/**
 * @brief Structure representing a configuration variable in the Aperture
 * project.
 */
typedef struct apConfigVariableRegisterParams {
    const char *name;           // name of the cvar
    const char *info;           // information about the cvar
    apConfigVariableType type;  // type of the cvar
    apUInt32 flags;             // flags
    union {
        apConfigVariableInt i;
        apConfigVariableFloat f;
        char *s;
        apBool b;
    } value;
} apConfigVariableRegisterParams;

/**
 * @brief Initializes the configuration variables (cvars) system.
 *
 * This function sets up the cvars system using the provided initialization
 * parameters.
 *
 * @param params A pointer to an apConfigInitParams structure containing the
 * initialization parameters.
 * @return An apError code indicating the success or failure of the
 * initialization.
 */
apError ap_cvar_init(apConfigInitParams *params);

/**
 * @brief Shuts down the cvar (configuration variable) system.
 *
 * This function is responsible for cleaning up and releasing any resources
 * associated with the cvar system. It should be called during the shutdown
 * process of the application to ensure proper cleanup.
 */
void ap_cvar_shutDown(void);

/**
 * @brief Registers a configuration variable with the given parameters.
 *
 * This function registers a configuration variable using the provided
 * parameters. It is used to add new configuration variables to the system.
 *
 * @param params A pointer to a structure containing the parameters for
 *               registering the configuration variable.
 *
 * @return Returns an error code of type apError indicating the success or
 *         failure of the registration process.
 */
apError ap_cvar_register(apConfigVariableRegisterParams *params);

/**
 * @brief Checks if a configuration variable (cvar) with the given name exists.
 *
 * @param name The name of the cvar to check.
 * @return apBool True if the cvar exists, false otherwise.
 */
apBool ap_cvar_exists(const char *name);

/**
 * @brief Sets the value of a configuration variable (cvar) to an integer.
 *
 * This function sets the value of a configuration variable identified by its
 * name to the specified integer value.
 *
 * @param name The name of the configuration variable to set.
 * @param value The integer value to set the configuration variable to.
 * @return Returns an error code of type apError indicating the success or
 * failure of the operation.
 */
apError ap_cvar_setInt(const char *name, apConfigVariableInt value);

/**
 * @brief Sets the value of a configuration variable (cvar) of type float.
 *
 * This function assigns a new floating-point value to a configuration variable
 * identified by its name.
 *
 * @param name The name of the configuration variable to set.
 * @param value The new floating-point value to assign to the configuration
 * variable.
 * @return Returns an error code of type apError indicating the success or
 * failure of the operation.
 */
apError ap_cvar_setFloat(const char *name, apConfigVariableFloat value);

/**
 * @brief Sets the value of a configuration variable (cvar) as a string.
 *
 * This function assigns a new string value to the specified configuration
 * variable.
 *
 * @param name The name of the configuration variable to set.
 * @param value The new string value to assign to the configuration variable.
 * @return Returns an error code of type apError indicating the success or
 * failure of the operation.
 */
apError ap_cvar_setString(const char *name, const char *value);

/**
 * @brief Sets the value of a boolean configuration variable.
 *
 * This function sets the value of a configuration variable identified by its
 * name to the specified boolean value.
 *
 * @param name The name of the configuration variable to set.
 * @param value The boolean value to set the configuration variable to.
 * @return Returns an error code of type apError indicating the success or
 * failure of the operation.
 */
apError ap_cvar_setBool(const char *name, apBool value);

/**
 * @brief Retrieves the integer value of a configuration variable (cvar) by its
 * name.
 *
 * This function searches for a configuration variable with the specified name
 * and retrieves its integer value if it exists.
 *
 * @param name The name of the configuration variable to retrieve.
 * @param value A pointer to an integer where the value of the configuration
 * variable will be stored.
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_cvar_getInt(const char *name, apConfigVariableInt *value);

/**
 * @brief Retrieves the value of a configuration variable (cvar) as a
 * floating-point number.
 *
 * This function searches for a configuration variable by its name and retrieves
 * its value as a 32-bit floating-point number. The retrieved value is stored in
 * the location pointed to by the `value` parameter.
 *
 * @param name The name of the configuration variable to retrieve.
 * @param value A pointer to a 32-bit floating-point variable where the
 * retrieved value will be stored.
 * @return An error code of type `apError` indicating the success or failure of
 * the operation.
 */
apError ap_cvar_getFloat(const char *name, apConfigVariableFloat *value);

/**
 * @brief Retrieves the value of a configuration variable as a string.
 *
 * @param name The name of the configuration variable to retrieve.
 * @param value A structure to store the retrieved string value.
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_cvar_getString(const char *name, apConfigVariableString value);

/**
 * @brief Retrieves the boolean value of a configuration variable (cvar) by its
 * name.
 *
 * @param name The name of the configuration variable to retrieve.
 * @param value A pointer to an apBool where the retrieved value will be stored.
 * @return An apError indicating the success or failure of the operation.
 */
apError ap_cvar_getBool(const char *name, apBool *value);

/**
 * @brief Registers and sets the default values for all configuration variables.
 *
 * This function initializes all configuration variables to their default
 * values.
 */
void ap_cvar_setDefaults(void);

/**
 * @brief Retrieves the type of a configuration variable.
 *
 * This function returns the type of the configuration variable specified by its
 * name.
 *
 * @param name The name of the configuration variable.
 * @return The type of the configuration variable as an apConfigVariableType.
 */
apConfigVariableType ap_cvar_getType(const char *name);

#endif  // AP_CVAR_CORE_H
