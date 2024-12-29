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

#include <stdarg.h>
#include <stdio.h>

// clang-format off
#include "aperture/log.h"
// clang-format on

static apLogLevel g_log_level = AP_LOG_LEVEL_DEFAULT;  // Log level

// ---------------------------------------------------------
void ap_log_setLevel(apLogLevel level) {
    // Set the log level
    g_log_level = level;
}

// ---------------------------------------------------------
APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wswitch-default")
// NOLINTBEGIN(cert-err33-c)
void ap_log_msg(apLogLevel level, const char *func, const apInt16 line,
                const char *fmt, ...) {
    va_list args;               // Variable argument list
    char msg[AP_LOG_MSG_SIZE];  // Message buffer
    int ret;                    // Return value of vsnprintf

    // Check if the log level is less than the current log level
    if (level < g_log_level) {
        return;
    }

    // Format the message
    va_start(args, fmt);
    ret = vsnprintf(msg, AP_LOG_MSG_SIZE, fmt, args);
    if (ret < 0) {
        fprintf(stderr, "[ERROR] Failed to format log message\n");
        return;
    }
    va_end(args);

    // Print the message
    switch (level) {
        case AP_LOG_LEVEL_DEBUG:
            fprintf(stdout, "[DEBUG] %s:%d: %s\n", func, line, msg);
            break;
        case AP_LOG_LEVEL_INFO:
            fprintf(stdout, "[INFO] %s:%d: %s\n", func, line, msg);
            break;
        case AP_LOG_LEVEL_WARN:
            fprintf(stdout, "[WARN] %s:%d: %s\n", func, line, msg);
            break;
        case AP_LOG_LEVEL_ERROR:
            fprintf(stderr, "[ERROR] %s:%d: %s\n", func, line, msg);
            break;
        case AP_LOG_LEVEL_FATAL:
            fprintf(stderr, "[FATAL] %s:%d: %s\n", func, line, msg);
            break;
        case AP_LOG_LEVEL_TEST:
            // Do nothing
            break;
    }
}
// NOLINTEND(cert-err33-c)
APERTURE_CLANG_SUPPRESS_WARNING_POP
