# CMakeLists.txt
# ~~~
# aperture: root build file

# -------------------------------------------------------
# Essentials
# -------------------------------------------------------
cmake_minimum_required(VERSION 3.20)
set(APERTURE_PROJ aperture)
set(APERTURE_LIB "lib${APERTURE_PROJ}")
set(APERTURE_EXE "${APERTURE_PROJ}")

# Project name
project(${APERTURE_PROJ} VERSION 0.0.0)

# Include CMake options
include(cmake/options.cmake)

# Include platform-specific configurations
include(cmake/platform.cmake)

# Include the compiler configuration
include(cmake/compiler.cmake)

# General configuration
include(cmake/config.cmake)

# -------------------------------------------------------
# Dependencies
# See: vcpkg.json
# -------------------------------------------------------
find_package(SDL3 CONFIG REQUIRED) # SDL3
find_package(xxHash CONFIG REQUIRED) # xxHash: hashing library
find_package(Vulkan REQUIRED) # Vulkan: graphics API

# -------------------------------------------------------
# Main library configuration
# -------------------------------------------------------

# Source files
file(GLOB_RECURSE APERTURE_SRC_BASE src/*.c)
list(REMOVE_ITEM APERTURE_SRC_BASE ${CMAKE_CURRENT_SOURCE_DIR}/src/main.c) # remove main.c since it's not part of the library but part of the executable

# Define the library target
add_library(${APERTURE_LIB} STATIC
    ${APERTURE_SRC_BASE}
)

# Compiler and linker flags
Aperture_SetCompilerFlags(${APERTURE_LIB})
Aperture_SetLinkerFlags(${APERTURE_LIB})

# Include directories
target_include_directories(${APERTURE_LIB} PRIVATE src include)

# GLSL shaders: Vulkan
# ###########################
# Ensure shaders are compiled before building the executable
add_subdirectory(src/gl/vk/shaders)
add_dependencies(${APERTURE_LIB} generate_shader_headers)

# Libraries and dependencies
# CONTINUEHERE: Add libshaderc
target_link_libraries(
    ${APERTURE_LIB} PRIVATE SDL3::SDL3 xxHash::xxhash Vulkan::Vulkan)

# -------------------------------------------------------
# Executable configuration
# -------------------------------------------------------

# Define the executable target
if(APERTURE_PLATFORM_WINDOWS)
    # In a normal world, everything would use the same main.c file
    # but Windows is a bit special
    add_executable(${APERTURE_EXE} WIN32 src/sys/win32/main.c)
else()
    add_executable(${APERTURE_EXE} src/sys/unix/main.c)
endif()

# Compiler and linker flags
Aperture_SetCompilerFlags(${APERTURE_EXE})
Aperture_SetLinkerFlags(${APERTURE_EXE})

# Include directories
target_include_directories(${APERTURE_EXE} PRIVATE src include)

# Link the executable with the library
target_link_libraries(${APERTURE_EXE} PRIVATE ${APERTURE_LIB})

# -------------------------------------------------------
# Unit tests
# -------------------------------------------------------
enable_testing() # we need to enable them at this point
add_subdirectory(test)

# -------------------------------------------------------
# Benchmarks
# -------------------------------------------------------
add_subdirectory(bench)

# -------------------------------------------------------
# Examples
# -------------------------------------------------------
add_subdirectory(examples)
