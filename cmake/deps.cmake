# deps.cmake
# ~~~
# Santería: dependencies

# -------------------------------------------------------
# Dependencies
# See: vcpkg.json
# -------------------------------------------------------

# SDL3: main platform abstraction library
# -------------------------------------------------------
find_package(SDL3 CONFIG REQUIRED)
list(APPEND APERTURE_DEPS SDL3::SDL3)

# xxHash: hashing library
# -------------------------------------------------------
find_package(xxHash CONFIG REQUIRED)
list(APPEND APERTURE_DEPS xxHash::xxhash)

# Vulkan: graphics API
# -------------------------------------------------------
find_package(Vulkan REQUIRED COMPONENTS shaderc_combined)
list(APPEND APERTURE_DEPS Vulkan::Vulkan)
list(APPEND APERTURE_DEPS Vulkan::shaderc_combined)

# stdc++: C++ standard library (required for some platforms)
# stdc++: this is required at least for libshaderc_combined.a in Linux
# -------------------------------------------------------
if(NOT SANTERIA_PLATFORM_WINDOWS)
    list(APPEND APERTURE_DEPS stdc++)
endif()
