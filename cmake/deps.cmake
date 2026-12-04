# deps.cmake
# ~~~
# Santería: dependencies

# -------------------------------------------------------
# Dependencies
# All dependencies are expected to be installed system-wide.
# -------------------------------------------------------

# SDL3: main platform abstraction library
# -------------------------------------------------------
find_package(SDL3 CONFIG REQUIRED)
list(APPEND S_DEPS SDL3::SDL3)

# xxHash: hashing library
# -------------------------------------------------------
find_package(xxHash CONFIG QUIET)
if(TARGET xxHash::xxhash)
    list(APPEND S_DEPS xxHash::xxhash)
else()
    # Some distros (e.g. Arch) ship only a pkg-config file, no CMake config
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(xxhash REQUIRED IMPORTED_TARGET libxxhash)
    list(APPEND S_DEPS PkgConfig::xxhash)
endif()

# Vulkan: graphics API
# -------------------------------------------------------
find_package(Vulkan REQUIRED COMPONENTS shaderc_combined)
list(APPEND S_DEPS Vulkan::Vulkan)
list(APPEND S_DEPS Vulkan::shaderc_combined)

# Some distros (e.g. Arch) ship a libshaderc_combined.a that does not bundle
# glslang and SPIRV-Tools, so link them separately when they are found.
# The LunarG SDK bundles them, so nothing is added there.
# -------------------------------------------------------
if(NOT SANTERIA_PLATFORM_WINDOWS)
    foreach(lib glslang SPIRV SPIRV-Tools-opt SPIRV-Tools)
        find_library(SANTERIA_LIB_${lib} NAMES ${lib})
        if(SANTERIA_LIB_${lib})
            list(APPEND S_DEPS ${SANTERIA_LIB_${lib}})
        endif()
    endforeach()
endif()

# libm: C math library (sinf, cosf, tanf, sqrtf)
# Part of the C runtime on Windows; a separate library elsewhere.
# -------------------------------------------------------
if(NOT SANTERIA_PLATFORM_WINDOWS)
    list(APPEND S_DEPS m)
endif()

# stdc++: C++ standard library (required for some platforms)
# stdc++: this is required at least for libshaderc_combined.a in Linux
# -------------------------------------------------------
if(NOT SANTERIA_PLATFORM_WINDOWS)
    list(APPEND S_DEPS stdc++)
endif()
