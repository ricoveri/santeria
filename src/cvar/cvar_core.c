/*
 * Santería - A game engine in C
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
    snConfigVariableInt i;
    snConfigVariableFloat f;
    snConfigVariableString s;
    snBool b;
} apConfigVariableValue;

/**
 * @brief Structure representing a configuration variable in the Aperture
 * project.
 */
typedef struct apConfigVariable {
    char name[SN_CVAR_MAX_NAME_LEN];  // name of the cvar
    apConfigVariableValue value;      // value of the cvar
    snConfigVariableType type;        // type of the cvar
    snConfigVariableString info;      // information about the cvar
    snUInt32 flags;                   // flags
} apConfigVariable;

static snMemoryAllocator *g_cvar_malloc = NULL;  // memory allocator
static snHashMap *g_cvar_map = NULL;  // hashmap for configuration variables
static snBool g_cvar_init = false;    // initialization flag

// ---------------------------------------------------------
snError sn_cvar_init(snConfigInitParams *params) {
    // sanity checks
    SN_ASSERT(params != NULL);
    SN_ASSERT(params->mem_allocator != NULL);

    snError err;
    snConfigOptions options = {0};  // argument parsing options

    // parse arguments
    if (params->parse_cmd_line) {
        SN_ASSERT(params->argc > 0);
        SN_ASSERT(params->argv != NULL);

        // parse arguments
        err = sn_cvar_parseArgs(params->argc, params->argv, &options);
        if (err != SN_OK) {
            // let the caller know if the help flag was set
            if (options.help) {
                return SN_ERR_CVAR_HELP_REQUESTED;
            }
            return err;
        }
    }

    // create hashmap
    err = sn_cl_hmapNew(&g_cvar_map, SN_CVAR_MAP_SIZE, params->mem_allocator);
    if (err != SN_OK) {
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
        sn_cvar_setDefaults();
    }

    // set up cvars from config file
    // ---------------------------------------------------------
    if (options.config_file != NULL) {
        // set up from config file
        err = sn_cvar_setFromConfigFile(options.config_file);
        if (err != SN_OK) {
            // it is not a deal breaker if the config file is not found or
            // cannot be read
            SN_LOG_WARN("cvar: failed to set up from config file: %s",
                        options.config_file);
        }
    } else {
        SN_LOG_WARN("cvar: no configuration file specified");
    }

    SN_LOG_DEBUG("cvar: initialized: max capacity: %d", SN_CVAR_MAP_SIZE);
    SN_LOG_DEBUG("cvar: max name length: %d", SN_CVAR_MAX_NAME_LEN);
    SN_LOG_DEBUG("cvar: max string length: %d", SN_CVAR_MAX_STR_SIZE);

    return SN_OK;
}

/**
 * @brief Purges all values in the internal hash map.
 *
 * This function is used to delete all configuration variables
 */
static inline void ap_cvar_purge(void) {
    // iterate through the hashmap and deallocate all the cvars
    for (snHashMapIterator *itr = sn_cl_hmapIterBegin(g_cvar_map);
         !ap_cl_hmapIterEnd(itr); ap_cl_hmapIterNext(itr)) {
        // get the cvar
        apConfigVariable *cvar = (apConfigVariable *)ap_cl_hmapIterGet(itr);

        // deallocate the cvar
        SN_MEM_FREE(g_cvar_malloc, cvar);
    }
}

// ---------------------------------------------------------
void sn_cvar_shutDown(void) {
    if (g_cvar_map) {
        ap_cvar_purge();                // purge all cvars
        sn_cl_hmapDestroy(g_cvar_map);  // destroy the hashmap
    }

    // reset global variables
    g_cvar_map = NULL;     // reset the hashmap
    g_cvar_malloc = NULL;  // reset the memory allocator
    g_cvar_init = false;   // reset the initialization flag
}

// ---------------------------------------------------------
snError sn_cvar_register(snConfigVariableRegisterParams *params) {
    // sanity checks
    SN_ASSERT(params != NULL);
    SN_ASSERT(params->name != NULL);
    SN_ASSERT(g_cvar_init);

    snError err;

    // create a new cvar
    apConfigVariable *new_cvar;
    err = sn_mem_malloc(g_cvar_malloc, (void **)&new_cvar,
                        sizeof(apConfigVariable));
    if (err != SN_OK) {
        SN_RETURN_ERR(SN_ERR_CVAR_INIT, "cvar: %s: failed to register cvar: %s",
                      params->name, sn_err_getLastError());
    }

    // set up the new cvar
    SN_MEM_ZERO(new_cvar, sizeof(apConfigVariable));  // set up mem

    // name: dest_size is assumed to be SN_CVAR_MAX_NAME_LEN
#ifdef SN_HAS_strncpy_s
    strncpy_s(new_cvar->name, SN_CVAR_MAX_NAME_LEN, params->name,
              SN_CVAR_MAX_NAME_LEN);
#else
    strncpy(new_cvar->name, params->name, SN_CVAR_MAX_NAME_LEN);
#endif
    new_cvar->type = params->type;    // type
    new_cvar->flags = params->flags;  // flags

    // info: dest_size is assumed to be SN_CVAR_MAX_STR_SIZE
#ifdef SN_HAS_strncpy_s
    strncpy_s(new_cvar->info, SN_CVAR_MAX_STR_SIZE, params->info,
              SN_CVAR_MAX_STR_SIZE);
#else
    strncpy(new_cvar->info, params->info, SN_CVAR_MAX_STR_SIZE);
#endif

    // value
    switch (params->type) {
        case SN_CVAR_TYPE_INT:
            new_cvar->value.i = params->value.i;
            break;
        case SN_CVAR_TYPE_FLOAT:
            new_cvar->value.f = params->value.f;
            break;
        case SN_CVAR_TYPE_STRING:
            // set the string value: dest_size is assumed to be
#ifdef SN_HAS_strncpy_s
            strncpy_s(new_cvar->value.s, SN_CVAR_MAX_STR_SIZE, params->value.s,
                      SN_CVAR_MAX_STR_SIZE);
#else
            strncpy(new_cvar->value.s, params->value.s, SN_CVAR_MAX_STR_SIZE);
#endif
            break;
        case SN_CVAR_TYPE_BOOL:
            new_cvar->value.b = params->value.b;
            break;
        case SN_CVAR_TYPE_NONE:
            break;
    }

    // Insert the cvar into the hashmap
    err = sn_cl_hmapUpsert(g_cvar_map, params->name, new_cvar);
    if (err != SN_OK) {
        // deallocate the cvar
        SN_MEM_FREE(g_cvar_malloc, new_cvar);
        // return error
        SN_RETURN_ERR(err, "cvar: %s: failed to register cvar: %s",
                      params->name, sn_err_getLastError());
    }

    SN_LOG_INFO("cvar: %s: registered cvar", params->name);

    return SN_OK;
}

// ---------------------------------------------------------
snBool sn_cvar_exists(const char *name) {
    // sanity checks
    SN_ASSERT(name != NULL);
    SN_ASSERT(g_cvar_init);
    SN_ASSERT(g_cvar_map);

    // check if the cvar exists
    apConfigVariable *cvar;
    return sn_cl_hmapGet(g_cvar_map, name, (void **)&cvar) == SN_OK;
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
static inline snError ap_cvar_set(const char *name, void *value,
                                  snConfigVariableType type) {
    // sanity checks
    SN_ASSERT(name != NULL);
    SN_ASSERT(g_cvar_init);
    SN_ASSERT(g_cvar_map);

    apConfigVariable *cvar;

    // check if the cvar exists
    if (!sn_cvar_exists(name)) {
        SN_RETURN_ERR(SN_ERR_CVAR_NOT_FOUND, "cvar not found");
    }

    // get the cvar (we don't purposefully check the return value since
    // sn_cvar_exists already did)
    sn_cl_hmapGet(g_cvar_map, name, (void **)&cvar);

    // check if the cvar is read-only
    if (cvar->flags & SN_CVAR_READONLY) {
        SN_RETURN_ERR(SN_ERR_CVAR_INTEGRITY, "cvar is read-only");
    }

    // check if the cvar is of the correct type
    if (cvar->type != type) {
        SN_RETURN_ERR(SN_ERR_CVAR_INTEGRITY, "incompatible type");
    }

    // update the cvar
    switch (type) {
        case SN_CVAR_TYPE_INT:
            cvar->value.i = *(snConfigVariableInt *)value;
            break;
        case SN_CVAR_TYPE_FLOAT:
            cvar->value.f = *(snConfigVariableFloat *)value;
            break;
        case SN_CVAR_TYPE_STRING:
            // check if the string is too long
            if (strlen((char *)value) >= SN_CVAR_MAX_STR_SIZE) {
                SN_RETURN_ERR(SN_ERR_CVAR_INTEGRITY, "string too long");
            }
            // set the string value: dest_size is assumed to be
            // SN_CVAR_MAX_STR_SIZE
#ifdef SN_HAS_strncpy_s
            strncpy_s(cvar->value.s, SN_CVAR_MAX_STR_SIZE, (char *)value,
                      SN_CVAR_MAX_STR_SIZE);
#else
            strncpy(cvar->value.s, (char *)value, SN_CVAR_MAX_STR_SIZE);
#endif
            break;
        case SN_CVAR_TYPE_BOOL:
            cvar->value.b = *(snBool *)value;
            break;
        case SN_CVAR_TYPE_NONE:
            break;
    }

    SN_LOG_DEBUG("cvar: %s => %p", name, value);

    // NOTE: we don't need to update the cvar hashmap (g_cvar_map) since it
    // is only hosting cvar pointers
    // and not the actual cvar contents themselves

    return SN_OK;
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
static inline snError ap_cvar_get(const char *name, void *value,
                                  snConfigVariableType type) {
    // sanity checks
    SN_ASSERT(name != NULL);
    SN_ASSERT(g_cvar_init);
    SN_ASSERT(g_cvar_map);

    apConfigVariable *cvar = NULL;

    // check if the cvar exists
    if (!sn_cvar_exists(name)) {
        SN_RETURN_ERR(SN_ERR_CVAR_NOT_FOUND, "cvar not found");
    }

    // get the cvar (we don't purposefully check the return value since
    // sn_cvar_exists already did)
    sn_cl_hmapGet(g_cvar_map, name, (void **)&cvar);

    // check if the cvar is of the correct type
    if (cvar->type != type) {
        SN_RETURN_ERR(SN_ERR_CVAR_INTEGRITY, "incompatible type");
    }

    // get the cvar value
    switch (type) {
        case SN_CVAR_TYPE_INT:
            *(snConfigVariableInt *)value = cvar->value.i;
            break;
        case SN_CVAR_TYPE_FLOAT:
            *(snConfigVariableFloat *)value = cvar->value.f;
            break;
        case SN_CVAR_TYPE_STRING:
            // retrieve the string value: dest_size is assumed to be
            // SN_CVAR_MAX_STR_SIZE
#ifdef SN_HAS_strncpy_s
            strncpy_s((char *)value, SN_CVAR_MAX_STR_SIZE, cvar->value.s,
                      SN_CVAR_MAX_STR_SIZE);
#else
            strncpy((char *)value, cvar->value.s, SN_CVAR_MAX_STR_SIZE);
#endif
            break;
        case SN_CVAR_TYPE_BOOL:
            *(snBool *)value = cvar->value.b;
            break;
        case SN_CVAR_TYPE_NONE:
            break;
    }

    return SN_OK;
}

// ---------------------------------------------------------
snConfigVariableType sn_cvar_getType(const char *name) {
    // sanity checks
    SN_ASSERT(name != NULL);
    SN_ASSERT(g_cvar_init);
    SN_ASSERT(g_cvar_map);

    apConfigVariable *cvar = NULL;

    // check if the cvar exists
    if (!sn_cvar_exists(name)) {
        return SN_CVAR_TYPE_NONE;
    }

    // get the cvar (we don't purposefully check the return value since
    // sn_cvar_exists already did)
    sn_cl_hmapGet(g_cvar_map, name, (void **)&cvar);

    return cvar->type;
}

// ---------------------------------------------------------
snError sn_cvar_setInt(const char *name, snConfigVariableInt value) {
    return ap_cvar_set(name, &value, SN_CVAR_TYPE_INT);
}

// ---------------------------------------------------------
snError sn_cvar_setFloat(const char *name, snConfigVariableFloat value) {
    return ap_cvar_set(name, &value, SN_CVAR_TYPE_FLOAT);
}

// ---------------------------------------------------------
snError sn_cvar_setString(const char *name, const char *value) {
    return ap_cvar_set(name, (void *)value, SN_CVAR_TYPE_STRING);
}

// ---------------------------------------------------------
snError sn_cvar_setBool(const char *name, snBool value) {
    return ap_cvar_set(name, &value, SN_CVAR_TYPE_BOOL);
}

// ---------------------------------------------------------
snError sn_cvar_getInt(const char *name, snConfigVariableInt *value) {
    return ap_cvar_get(name, value, SN_CVAR_TYPE_INT);
}

// ---------------------------------------------------------
snError sn_cvar_getFloat(const char *name, snConfigVariableFloat *value) {
    return ap_cvar_get(name, value, SN_CVAR_TYPE_FLOAT);
}

// ---------------------------------------------------------
snError sn_cvar_getString(const char *name, snConfigVariableString value) {
    return ap_cvar_get(name, value, SN_CVAR_TYPE_STRING);
}

// ---------------------------------------------------------
snError sn_cvar_getBool(const char *name, snBool *value) {
    return ap_cvar_get(name, value, SN_CVAR_TYPE_BOOL);
}
