/*
 * ex_log.c
 * ---------------
 * Example of using the logging functions in the PAL.
 */

#include <stdio.h>

#include "aperture/log.h"

static void log_messages_above_level(apLogLevel level) {
    // Set the log level
    ap_log_setLevel(level);

    // Log some messages
    printf("---\n");
    AP_LOG_DEBUG("This is a debug message");
    AP_LOG_INFO("This is an info message");
    AP_LOG_WARN("This is a warning message");
    AP_LOG_ERROR("This is an error message");
    AP_LOG_FATAL("This is a fatal message");
}

int main(void) {
    // Log messages above the debug level
    printf("==> Log messages above the debug level\n");
    log_messages_above_level(AP_LOG_LEVEL_DEBUG);

    // Log messages above the info level
    printf("==> Log messages above the info level\n");
    log_messages_above_level(AP_LOG_LEVEL_INFO);

    // Log messages above the warning level
    printf("==> Log messages above the warning level\n");
    log_messages_above_level(AP_LOG_LEVEL_WARN);

    // Log messages above the error level
    printf("==> Log messages above the error level\n");
    log_messages_above_level(AP_LOG_LEVEL_ERROR);

    // Log messages above the fatal level
    printf("==> Log messages above the fatal level\n");
    log_messages_above_level(AP_LOG_LEVEL_FATAL);

    return 0;
}
