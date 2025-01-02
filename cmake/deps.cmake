# deps.cmake
# ~~~
# aperture: dependencies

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

# FIXME: remove me
# FIXME: this makes it possible to link against libraries built in C++
# FIXME: or at least it makes it possible to link against libshaderc_combined
# stdc++: C++ standard library
# -------------------------------------------------------
list(APPEND APERTURE_DEPS stdc++)
