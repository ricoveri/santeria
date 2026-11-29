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

# stdc++: C++ standard library (required for some platforms)
# stdc++: this is required at least for libshaderc_combined.a in Linux
# -------------------------------------------------------
if(NOT SANTERIA_PLATFORM_WINDOWS)
    list(APPEND S_DEPS stdc++)
endif()
