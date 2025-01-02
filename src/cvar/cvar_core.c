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
 * Configuration variables (core functionality)
 */

#include <string.h>

// clang-format off
#include "aperture/log.h"
#include "aperture/collection/cl_hashmap.h"
#include "aperture/cvar/cvar_args.h"
#include "aperture/cvar/cvar_configfile.h"
#include "aperture/cvar/cvar_core.h"
#include "aperture/memory/memory.h"
// clang-format on

/**
 * @union apConfigVariableValue
 * @brief A union to represent the value of a configuration variable.
 *
 * This union is used to store different types of values for configuration
 * variables in the application. It allows a single variable to hold
 * different types of data, such as integers, floats, or strings.
 */
typedef union apConfigVariableValue {
    apConfigVariableInt i;
    apConfigVariableFloat f;
    apConfigVariableString s;
    apBool b;
} apConfigVariableValue;

/**
 * @brief Structure representing a configuration variable in the Aperture
 * project.
 */
typedef struct apConfigVariable {
    char name[AP_CVAR_MAX_NAME_LEN];  // name of the cvar
    apConfigVariableValue value;      // value of the cvar
    apConfigVariableType type;        // type of the cvar
    apConfigVariableString info;      // information about the cvar
    apUInt32 flags;                   // flags
} apConfigVariable;

static apMemoryAllocator *g_cvar_malloc = NULL;  // memory allocator
static apHashMap *g_cvar_map = NULL;  // hashmap for configuration variables
static apBool g_cvar_init = false;    // initialization flag

// ---------------------------------------------------------
apError ap_cvar_init(apConfigInitParams *params) {
    // sanity checks
    AP_ASSERT(params != NULL);
    AP_ASSERT(params->mem_allocator != NULL);

    apError err;
    apConfigOptions options = {0};  // argument parsing options

    // parse arguments
    if (params->parse_cmd_line) {
        AP_ASSERT(params->argc > 0);
        AP_ASSERT(params->argv != NULL);

        // parse arguments
        err = ap_cvar_parseArgs(params->argc, params->argv, &options);
        if (err != AP_OK) {
            // let the caller know if the help flag was set
            if (options.help) {
                return AP_ERR_CVAR_HELP_REQUESTED;
            }
            return err;
        }
    }

    // create hashmap
    err = ap_cl_hmapNew(&g_cvar_map, AP_CVAR_MAP_SIZE, params->mem_allocator);
    if (err != AP_OK) {
        return err;
    }

    // From this point, we can declare
    // that the initialization process has been successful

    // set the init flag
    g_cvar_init = true;

    // set the malloc pointer
    g_cvar_malloc = params->mem_allocator;

    // and now, we proceed to setup all the configuration variables
    if (params->setup_defaults) {
        ap_cvar_setDefaults();
    }

    // set up cvars from config file
    // ---------------------------------------------------------
    if (options.config_file != NULL) {
        // set up from config file
        err = ap_cvar_setFromConfigFile(options.config_file);
        if (err != AP_OK) {
            // it is not a deal breaker if the config file is not found or
            // cannot be read
            AP_LOG_WARN("cvar: failed to set up from config file: %s",
                        options.config_file);
        }
    } else {
        AP_LOG_WARN("cvar: no configuration file specified");
    }

    AP_LOG_DEBUG("cvar: initialized: max capacity: %d", AP_CVAR_MAP_SIZE);
    AP_LOG_DEBUG("cvar: max name length: %d", AP_CVAR_MAX_NAME_LEN);
    AP_LOG_DEBUG("cvar: max string length: %d", AP_CVAR_MAX_STR_SIZE);

    return AP_OK;
}

/**
 * @brief Purges all values in the internal hash map.
 *
 * This function is used to delete all configuration variables
 */
static inline void ap_cvar_purge(void) {
    // iterate through the hashmap and deallocate all the cvars
    for (apHashMapIterator *itr = ap_cl_hmapIterBegin(g_cvar_map);
         !ap_cl_hmapIterEnd(itr); ap_cl_hmapIterNext(itr)) {
        // get the cvar
        apConfigVariable *cvar = (apConfigVariable *)ap_cl_hmapIterGet(itr);

        // deallocate the cvar
        AP_MEM_FREE(g_cvar_malloc, cvar);
    }
}

// ---------------------------------------------------------
void ap_cvar_shutDown(void) {
    if (g_cvar_map) {
        ap_cvar_purge();                // purge all cvars
        ap_cl_hmapDestroy(g_cvar_map);  // destroy the hashmap
    }

    // reset global variables
    g_cvar_map = NULL;     // reset the hashmap
    g_cvar_malloc = NULL;  // reset the memory allocator
    g_cvar_init = false;   // reset the initialization flag
}

// ---------------------------------------------------------
apError ap_cvar_register(apConfigVariableRegisterParams *params) {
    // sanity checks
    AP_ASSERT(params != NULL);
    AP_ASSERT(params->name != NULL);
    AP_ASSERT(g_cvar_init);

    apError err;

    // create a new cvar
    apConfigVariable *new_cvar;
    err = ap_mem_malloc(g_cvar_malloc, (void **)&new_cvar,
                        sizeof(apConfigVariable));
    if (err != AP_OK) {
        AP_RETURN_ERR(AP_ERR_CVAR_INIT, "cvar: %s: failed to register cvar: %s",
                      params->name, ap_err_getLastError());
    }

    // set up the new cvar
    AP_MEM_ZERO(new_cvar, sizeof(apConfigVariable));  // set up mem

    // name: dest_size is assumed to be AP_CVAR_MAX_NAME_LEN
#ifdef AP_HAS_strncpy_s
    strncpy_s(new_cvar->name, AP_CVAR_MAX_NAME_LEN, params->name,
              AP_CVAR_MAX_NAME_LEN);
#else
    strncpy(new_cvar->name, params->name, AP_CVAR_MAX_NAME_LEN);
#endif
    new_cvar->type = params->type;    // type
    new_cvar->flags = params->flags;  // flags

    // info: dest_size is assumed to be AP_CVAR_MAX_STR_SIZE
#ifdef AP_HAS_strncpy_s
    strncpy_s(new_cvar->info, AP_CVAR_MAX_STR_SIZE, params->info,
              AP_CVAR_MAX_STR_SIZE);
#else
    strncpy(new_cvar->info, params->info, AP_CVAR_MAX_STR_SIZE);
#endif

    // value
    switch (params->type) {
        case AP_CVAR_TYPE_INT:
            new_cvar->value.i = params->value.i;
            break;
        case AP_CVAR_TYPE_FLOAT:
            new_cvar->value.f = params->value.f;
            break;
        case AP_CVAR_TYPE_STRING:
            // set the string value: dest_size is assumed to be
#ifdef AP_HAS_strncpy_s
            strncpy_s(new_cvar->value.s, AP_CVAR_MAX_STR_SIZE, params->value.s,
                      AP_CVAR_MAX_STR_SIZE);
#else
            strncpy(new_cvar->value.s, params->value.s, AP_CVAR_MAX_STR_SIZE);
#endif
            break;
        case AP_CVAR_TYPE_BOOL:
            new_cvar->value.b = params->value.b;
            break;
        case AP_CVAR_TYPE_NONE:
            break;
    }

    // Insert the cvar into the hashmap
    err = ap_cl_hmapUpsert(g_cvar_map, params->name, new_cvar);
    if (err != AP_OK) {
        // deallocate the cvar
        AP_MEM_FREE(g_cvar_malloc, new_cvar);
        // return error
        AP_RETURN_ERR(err, "cvar: %s: failed to register cvar: %s",
                      params->name, ap_err_getLastError());
    }

    AP_LOG_INFO("cvar: %s: registered cvar", params->name);

    return AP_OK;
}

// ---------------------------------------------------------
apBool ap_cvar_exists(const char *name) {
    // sanity checks
    AP_ASSERT(name != NULL);
    AP_ASSERT(g_cvar_init);
    AP_ASSERT(g_cvar_map);

    // check if the cvar exists
    apConfigVariable *cvar;
    return ap_cl_hmapGet(g_cvar_map, name, (void **)&cvar) == AP_OK;
}

/**
 * @brief Sets the value of a configuration variable.
 *
 * This function sets the value of a configuration variable identified by
 * its name.
 *
 * @param name The name of the configuration variable to set.
 * @param value A pointer to the value to set for the configuration
 * variable.
 * @param type The type of the configuration variable.
 * @return An error code indicating the success or failure of the operation.
 */
static inline apError ap_cvar_set(const char *name, void *value,
                                  apConfigVariableType type) {
    // sanity checks
    AP_ASSERT(name != NULL);
    AP_ASSERT(g_cvar_init);
    AP_ASSERT(g_cvar_map);

    apConfigVariable *cvar;

    // check if the cvar exists
    if (!ap_cvar_exists(name)) {
        AP_RETURN_ERR(AP_ERR_CVAR_NOT_FOUND, "cvar not found");
    }

    // get the cvar (we don't purposefully check the return value since
    // ap_cvar_exists already did)
    ap_cl_hmapGet(g_cvar_map, name, (void **)&cvar);

    // check if the cvar is read-only
    if (cvar->flags & AP_CVAR_READONLY) {
        AP_RETURN_ERR(AP_ERR_CVAR_INTEGRITY, "cvar is read-only");
    }

    // check if the cvar is of the correct type
    if (cvar->type != type) {
        AP_RETURN_ERR(AP_ERR_CVAR_INTEGRITY, "incompatible type");
    }

    // update the cvar
    switch (type) {
        case AP_CVAR_TYPE_INT:
            cvar->value.i = *(apConfigVariableInt *)value;
            break;
        case AP_CVAR_TYPE_FLOAT:
            cvar->value.f = *(apConfigVariableFloat *)value;
            break;
        case AP_CVAR_TYPE_STRING:
            // check if the string is too long
            if (strlen((char *)value) >= AP_CVAR_MAX_STR_SIZE) {
                AP_RETURN_ERR(AP_ERR_CVAR_INTEGRITY, "string too long");
            }
            // set the string value: dest_size is assumed to be
            // AP_CVAR_MAX_STR_SIZE
#ifdef AP_HAS_strncpy_s
            strncpy_s(cvar->value.s, AP_CVAR_MAX_STR_SIZE, (char *)value,
                      AP_CVAR_MAX_STR_SIZE);
#else
            strncpy(cvar->value.s, (char *)value, AP_CVAR_MAX_STR_SIZE);
#endif
            break;
        case AP_CVAR_TYPE_BOOL:
            cvar->value.b = *(apBool *)value;
            break;
        case AP_CVAR_TYPE_NONE:
            break;
    }

    AP_LOG_DEBUG("cvar: %s => %p", name, value);

    // NOTE: we don't need to update the cvar hashmap (g_cvar_map) since it
    // is only hosting cvar pointers
    // and not the actual cvar contents themselves

    return AP_OK;
}

/**
 * @brief Retrieves the value of a configuration variable.
 *
 * This function fetches the value of a configuration variable specified by
 * its name.
 *
 * @param name The name of the configuration variable to retrieve.
 * @param value A pointer to a buffer where the retrieved value will be
 * stored.
 * @param type The type of the configuration variable.
 * @return An error code indicating the success or failure of the operation.
 */
static inline apError ap_cvar_get(const char *name, void *value,
                                  apConfigVariableType type) {
    // sanity checks
    AP_ASSERT(name != NULL);
    AP_ASSERT(g_cvar_init);
    AP_ASSERT(g_cvar_map);

    apConfigVariable *cvar = NULL;

    // check if the cvar exists
    if (!ap_cvar_exists(name)) {
        AP_RETURN_ERR(AP_ERR_CVAR_NOT_FOUND, "cvar not found");
    }

    // get the cvar (we don't purposefully check the return value since
    // ap_cvar_exists already did)
    ap_cl_hmapGet(g_cvar_map, name, (void **)&cvar);

    // check if the cvar is of the correct type
    if (cvar->type != type) {
        AP_RETURN_ERR(AP_ERR_CVAR_INTEGRITY, "incompatible type");
    }

    // get the cvar value
    switch (type) {
        case AP_CVAR_TYPE_INT:
            *(apConfigVariableInt *)value = cvar->value.i;
            break;
        case AP_CVAR_TYPE_FLOAT:
            *(apConfigVariableFloat *)value = cvar->value.f;
            break;
        case AP_CVAR_TYPE_STRING:
            // retrieve the string value: dest_size is assumed to be
            // AP_CVAR_MAX_STR_SIZE
#ifdef AP_HAS_strncpy_s
            strncpy_s((char *)value, AP_CVAR_MAX_STR_SIZE, cvar->value.s,
                      AP_CVAR_MAX_STR_SIZE);
#else
            strncpy((char *)value, cvar->value.s, AP_CVAR_MAX_STR_SIZE);
#endif
            break;
        case AP_CVAR_TYPE_BOOL:
            *(apBool *)value = cvar->value.b;
            break;
        case AP_CVAR_TYPE_NONE:
            break;
    }

    return AP_OK;
}

// ---------------------------------------------------------
apConfigVariableType ap_cvar_getType(const char *name) {
    // sanity checks
    AP_ASSERT(name != NULL);
    AP_ASSERT(g_cvar_init);
    AP_ASSERT(g_cvar_map);

    apConfigVariable *cvar = NULL;

    // check if the cvar exists
    if (!ap_cvar_exists(name)) {
        return AP_CVAR_TYPE_NONE;
    }

    // get the cvar (we don't purposefully check the return value since
    // ap_cvar_exists already did)
    ap_cl_hmapGet(g_cvar_map, name, (void **)&cvar);

    return cvar->type;
}

// ---------------------------------------------------------
apError ap_cvar_setInt(const char *name, apConfigVariableInt value) {
    return ap_cvar_set(name, &value, AP_CVAR_TYPE_INT);
}

// ---------------------------------------------------------
apError ap_cvar_setFloat(const char *name, apConfigVariableFloat value) {
    return ap_cvar_set(name, &value, AP_CVAR_TYPE_FLOAT);
}

// ---------------------------------------------------------
apError ap_cvar_setString(const char *name, const char *value) {
    return ap_cvar_set(name, (void *)value, AP_CVAR_TYPE_STRING);
}

// ---------------------------------------------------------
apError ap_cvar_setBool(const char *name, apBool value) {
    return ap_cvar_set(name, &value, AP_CVAR_TYPE_BOOL);
}

// ---------------------------------------------------------
apError ap_cvar_getInt(const char *name, apConfigVariableInt *value) {
    return ap_cvar_get(name, value, AP_CVAR_TYPE_INT);
}

// ---------------------------------------------------------
apError ap_cvar_getFloat(const char *name, apConfigVariableFloat *value) {
    return ap_cvar_get(name, value, AP_CVAR_TYPE_FLOAT);
}

// ---------------------------------------------------------
apError ap_cvar_getString(const char *name, apConfigVariableString value) {
    return ap_cvar_get(name, value, AP_CVAR_TYPE_STRING);
}

// ---------------------------------------------------------
apError ap_cvar_getBool(const char *name, apBool *value) {
    return ap_cvar_get(name, value, AP_CVAR_TYPE_BOOL);
}
