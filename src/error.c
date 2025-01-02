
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
 * error.c
 * ---------------
 * Error handling
 */

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// clang-format off
#include "aperture/error.h"
#include "aperture/limits.h"
// clang-format on

static char g_last_error[AP_ERR_MAX_LEN] = {0};  // last error message

// ---------------------------------------------------------
const char *ap_err_getLastError(void) { return g_last_error; }

// ---------------------------------------------------------
void ap_err_setLastError(const char *fmt, ...) {
    int ret;
    va_list args;

    va_start(args, fmt);  // reset the va_list
    ret = vsnprintf(g_last_error, AP_ERR_MAX_LEN, fmt, args);
    if (ret < 0) {
        // Handle encoding error
#ifdef AP_HAS_strncpy_s
        strncpy_s(g_last_error, AP_ERR_MAX_LEN, "Encoding error", _TRUNCATE);
#else
        strncpy(g_last_error, "Encoding error", AP_ERR_MAX_LEN);
#endif
    } else if (ret >= AP_ERR_MAX_LEN) {
        // Handle truncation
#ifdef AP_HAS_strncpy_s
        strncpy_s(g_last_error, AP_ERR_MAX_LEN, "Message truncated", _TRUNCATE);
#else
        strncpy(g_last_error, "Message truncated", AP_ERR_MAX_LEN);
#endif
    }
    va_end(args);  // cleanup
}
