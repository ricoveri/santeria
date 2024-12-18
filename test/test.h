/////////////////////////////////
// unit tests
/////////////////////////////////

#ifndef Test_H
#define Test_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/log.h"
#include "unity/unity.h"
// clang-format on

// Override the default log level for testing
APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wmacro-redefined")
#define AP_LOG_LEVEL_DEFAULT AP_LOG_LEVEL_TEST
APERTURE_CLANG_SUPPRESS_WARNING_POP

#endif  // Test_H
