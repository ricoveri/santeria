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

/* log.h
 * ---------------
 * Logging
 */

#ifndef AP_LOG_H
#define AP_LOG_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/types.h"
// clang-format on

#ifdef AP_CONFIG_DEBUG
#define AP_LOG_DEBUG(...) \
    ap_log_msg(AP_LOG_LEVEL_DEBUG, __func__, __LINE__, __VA_ARGS__)
#else
#define AP_LOG_DEBUG(...)
#endif

#define AP_LOG_INFO(...) \
    ap_log_msg(AP_LOG_LEVEL_INFO, __func__, __LINE__, __VA_ARGS__)
#define AP_LOG_WARN(...) \
    ap_log_msg(AP_LOG_LEVEL_WARN, __func__, __LINE__, __VA_ARGS__)
#define AP_LOG_ERROR(...) \
    ap_log_msg(AP_LOG_LEVEL_ERROR, __func__, __LINE__, __VA_ARGS__)
#define AP_LOG_FATAL(...) \
    ap_log_msg(AP_LOG_LEVEL_FATAL, __func__, __LINE__, __VA_ARGS__)
#define AP_LOG_TEST(...)  // noop

// Default log level
#ifndef AP_LOG_LEVEL_DEFAULT
#define AP_LOG_LEVEL_DEFAULT AP_LOG_LEVEL_INFO
#endif  // AP_LOG_LEVEL_DEFAULT

// Log message size
#define AP_LOG_MSG_SIZE 1024

/**
 * @enum apLogLevel
 * @brief Defines the log levels used in the Aperture logging system.
 *
 * This enumeration represents the different levels of logging severity.
 *
 * @var AP_LOG_LEVEL_DEBUG
 * Debug-level messages, typically used for development and debugging purposes.
 *
 * @var AP_LOG_LEVEL_INFO
 * Informational messages that highlight the progress of the application at a
 * coarse-grained level.
 *
 * @var AP_LOG_LEVEL_WARN
 * Warning messages that indicate a potential problem or important situation
 * that should be noted.
 *
 * @var AP_LOG_LEVEL_ERROR
 * Error messages that indicate a significant problem that has occurred, but the
 * application can still continue running.
 *
 * @var AP_LOG_LEVEL_FATAL
 * Fatal messages that indicate a severe problem that will likely lead to the
 * termination of the application.
 */
typedef enum {
    AP_LOG_LEVEL_DEBUG = 0,
    AP_LOG_LEVEL_INFO,
    AP_LOG_LEVEL_WARN,
    AP_LOG_LEVEL_ERROR,
    AP_LOG_LEVEL_FATAL,
    AP_LOG_LEVEL_TEST,  // for unit tests only (it suppresses all log messages)
} apLogLevel;

/**
 * @brief Sets the logging level for the application.
 *
 * This function configures the logging system to use the specified logging
 * level. The logging level determines the severity of messages that will be
 * logged.
 *
 * @param level The logging level to set. This should be one of the values
 * defined in the apLogLevel enumeration.
 */
void ap_log_setLevel(apLogLevel level);

/**
 * @brief Logs a message with a specified log level, function name, and line
 * number.
 *
 * This function logs a formatted message to the logging system. The message
 * format and arguments are specified similarly to printf.
 *
 * @param level The log level of the message.
 * @param func The name of the function where the log message is generated.
 * @param line The line number in the source file where the log message is
 * generated.
 * @param fmt The format string for the log message, similar to printf.
 * @param ... The arguments for the format string.
 *
 * @note The function uses the GCC format attribute to ensure that the format
 * string and arguments are checked at compile time.
 */
void ap_log_msg(apLogLevel level, const char *func, apInt16 line,
                const char *fmt, ...) __attribute__((format(printf, 4, 5)));

/* Attribute Declaration: The __attribute__((format(printf, 4, 5))) attribute is
added to the declaration of ap_err_setLastError. This tells the compiler that
the first argument (fmt) is a format string and the second argument is the start
of the variable arguments, similar to printf. Security: This helps catch format
string issues at compile time, reducing the risk of format string
vulnerabilities.*/
#endif  // AP_LOG_H
