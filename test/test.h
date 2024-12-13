/////////////////////////////////
// unit tests
/////////////////////////////////

#ifndef Test_H
#define Test_H

// clang-format off
#include "aperture/log.h"
#include "aperture/prereqs.h"
#include "unity/unity.h"
// clang-format on

// Override the default log level for testing
#define AP_LOG_LEVEL_DEFAULT AP_LOG_LEVEL_TEST

#endif  // Test_H
