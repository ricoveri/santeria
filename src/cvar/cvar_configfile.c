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
 * cvar_configfile.c
 * ---------------
 * Configuration variables (configuration file parsing)
 */

#include <stdlib.h>
#include <string.h>

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/log.h"
#include "aperture/error.h"
#include "aperture/cvar/cvar_core.h"
// clang-format on

// TOML library for parsing configuration files
// https://github.com/cktan/tomlc99
#include "toml.h"

// FIXME: clean me up
// ---------------------------------------------------------

// NOLINTBEGIN(readability-identifier-length)
apError ap_cvar_setFromConfigFile(const char* config_file) {
    FILE* fp;
    char errbuff[200];

    // sanity check
    AP_ASSERT(config_file != NULL);

    fp = fopen(config_file, "r");
    if (!fp) {
        AP_RETURN_ERR(AP_ERR_CVAR_CONFIG_FILE,
                      "cvar: cannot open configuration file: %s", config_file);
    }

    toml_table_t* conf = toml_parse_file(fp, errbuff, sizeof(errbuff));
    (void)fclose(fp);

    if (!conf) {
        AP_RETURN_ERR(AP_ERR_CVAR_CONFIG_FILE,
                      "cvar: cannot parse configuration file: %s", errbuff);
    }

    // 2. Traverse to a table.
    toml_table_t* config_table = toml_table_in(conf, "config");
    if (!config_table) {
        AP_RETURN_ERR(AP_ERR_CVAR_CONFIG_FILE, "%s: missing [config] table",
                      config_file);
    }

    // Traverse to all keys in the table
    for (int i = 0;; i++) {
        apError err;

        // Get the key
        const char* key = toml_key_in(config_table, i);
        if (!key) {
            break;
        }

        // Check if a cvar with the same name exists in the first place
        if (!ap_cvar_exists(key)) {
            AP_LOG_WARN("cvar: config: %s: unknown configuration variable",
                        key);
            continue;
        }

        // if so, get its type
        apConfigVariableType cvar_type = ap_cvar_getType(key);

        // values belonging to a key will be stored here
        toml_datum_t toml_value;

#define AP_LOG_WARN_CVAR_CONFIG_INVALID_VALUE(key)                 \
    AP_LOG_WARN(                                                   \
        "cvar: config: %s: failed to set configuration variable: " \
        "invalid value",                                           \
        key)

        // depending on its type, set its value and capture the error
        switch (cvar_type) {
            case AP_CVAR_TYPE_INT: {
                toml_value = toml_int_in(config_table, key);
                if (toml_value.ok) {
                    err = ap_cvar_setInt(key, toml_value.u.i);
                    if (err != AP_OK) {
                        AP_LOG_WARN_CVAR_CONFIG_INVALID_VALUE(key);
                    }
                } else {
                    AP_LOG_WARN_CVAR_CONFIG_INVALID_VALUE(key);
                }
                break;
            }
            case AP_CVAR_TYPE_FLOAT: {
                toml_value = toml_double_in(config_table, key);
                if (toml_value.ok) {
                    err = ap_cvar_setFloat(key, toml_value.u.d);
                    if (err != AP_OK) {
                        AP_LOG_WARN_CVAR_CONFIG_INVALID_VALUE(key);
                    }
                } else {
                    AP_LOG_WARN_CVAR_CONFIG_INVALID_VALUE(key);
                }
                break;
            }
            case AP_CVAR_TYPE_STRING: {
                toml_value = toml_string_in(config_table, key);
                if (toml_value.ok) {
                    err = ap_cvar_setString(key, toml_value.u.s);
                    if (err != AP_OK) {
                        AP_LOG_WARN_CVAR_CONFIG_INVALID_VALUE(key);
                    }
                } else {
                    AP_LOG_WARN_CVAR_CONFIG_INVALID_VALUE(key);
                }
                free(toml_value.u.s);  // only applicable to strings
                break;
            }
            case AP_CVAR_TYPE_BOOL: {
                toml_value = toml_bool_in(config_table, key);
                if (toml_value.ok) {
                    err = ap_cvar_setBool(key, toml_value.u.b);
                    if (err != AP_OK) {
                        AP_LOG_WARN_CVAR_CONFIG_INVALID_VALUE(key);
                    }
                } else {
                    AP_LOG_WARN_CVAR_CONFIG_INVALID_VALUE(key);
                }
                break;
            }
            default:
                break;
        }
    }

    // 4. Free memory
    toml_free(conf);

    return AP_OK;
}
// NOLINTEND(readability-identifier-length)
