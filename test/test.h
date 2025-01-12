/////////////////////////////////
// unit tests
/////////////////////////////////

#ifndef Test_H
#define Test_H

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/log.h"
#include "unity/unity.h"
// clang-format on

// Override the default log level for testing
SANTERIA_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Wmacro-redefined")
#define SN_LOG_LEVEL_DEFAULT SN_LOG_LEVEL_TEST
SANTERIA_CLANG_SUPPRESS_WARNING_POP

#endif  // Test_H
