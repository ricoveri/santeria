# CMakeLists.txt
# ~~~
# aperture: root build file

# Essentials
# ###########################
cmake_minimum_required(VERSION 3.20)
set(APERTURE_PROJ_NAME aperture)
set(APERTURE_LIB_NAME "lib${APERTURE_PROJ_NAME}")
set(APERTURE_EXE_NAME "${APERTURE_PROJ_NAME}")

# Project name
project(${APERTURE_PROJ_NAME} VERSION 0.0.0)

# Always export compile_commands.json
# This is useful for clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# C17 as the standard
set(CMAKE_C_STANDARD 17)

# Detect compiler
# ###########################
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    set(APERTURE_COMPILER_CLANG 1)
else()
    message(FATAL_ERROR "clang is the only compiler supported (compiler id: ${CMAKE_CXX_COMPILER_ID})")
endif()

# Detect platform
# ###########################
# Supported platforms: Windows and Linux
if(WIN32)
    set(APERTURE_PLATFORM_WINDOWS 1)
elseif(UNIX AND NOT APPLE)
    set(APERTURE_PLATFORM_LINUX 1)
else()
    message(FATAL_ERROR "unsupported platform")
endif()

# Dependencies
# See: vcpkg.json
# ###########################
find_package(SDL3 CONFIG REQUIRED) # SDL3
find_package(xxHash CONFIG REQUIRED) # xxHash: hashing library
find_package(Vulkan REQUIRED) # Vulkan: graphics API

# -------------------------------------------------------
# Configuration header
# -------------------------------------------------------

# Git commit hash
execute_process(
    COMMAND git rev-parse HEAD
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    OUTPUT_VARIABLE AP_GIT_COMMIT_HASH
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

# Generate the configuration header
configure_file(include/aperture/config.h.in ${CMAKE_CURRENT_SOURCE_DIR}/include/aperture/config.h)

# Utility functions
# -------------------------------------------------------

# Function to set compiler flags for a given target.
#
# This function sets the necessary compiler flags for the specified target.
#
# Parameters:
# target - The name of the target for which to set the compiler flags.
function(Aperture_SetCompilerFlags target)
    if(APERTURE_COMPILER_CLANG)
        # using Clang
        # see: https://clang.llvm.org/docs/UsersManual.html
        target_compile_options(${target} PRIVATE

            # at the moment, we are using -Wall -Wextra -Werror for diagnostics
            # -Weverythin gives all warnings, but it's been problematic
            # see: https://clang.llvm.org/docs/UsersManual.html#enabling-all-diagnostics
            -Wall # Enable all warnings
            -Wextra # Enable extra warnings
            -Werror # Treat warning as errors (strict mode from now on)
        )
    endif()
endfunction()

# -------------------------------------------------------

# Main library configuration
# -------------------------------------------------------

# Source files
file(GLOB_RECURSE APERTURE_SRC_BASE src/*.c)
list(REMOVE_ITEM APERTURE_SRC_BASE ${CMAKE_CURRENT_SOURCE_DIR}/src/main.c) # remove main.c since it's not part of the library but part of the executable

# Define the library target
add_library(${APERTURE_LIB_NAME} STATIC
    ${APERTURE_SRC_BASE}
)

# Compiler flags
Aperture_SetCompilerFlags(${APERTURE_LIB_NAME})

# Include directories
target_include_directories(${APERTURE_LIB_NAME} PRIVATE src include)

# GLSL shaders: Vulkan
# ###########################
# Ensure shaders are compiled before building the executable
add_subdirectory(src/gl/vk/shaders)
add_dependencies(${APERTURE_LIB_NAME} compile_shaders)

# Libraries and dependencies
target_link_libraries(
    ${APERTURE_LIB_NAME} PRIVATE SDL3::SDL3 xxHash::xxhash Vulkan::Vulkan)

# -------------------------------------------------------

# Executable configuration
# -------------------------------------------------------

# Define the executable target
if(APERTURE_PLATFORM_WINDOWS)
    # In a normal world, everything would use the same main.c file
    # but Windows is a bit special
    add_executable(${APERTURE_EXE_NAME} WIN32 src/sys/win32/win_main.c)
else()
    add_executable(${APERTURE_EXE_NAME} src/sys/unix/main.c)
endif()

# Compiler flags
Aperture_SetCompilerFlags(${APERTURE_EXE_NAME})

# Include directories
target_include_directories(${APERTURE_EXE_NAME} PRIVATE src include)

# Link the executable with the library
target_link_libraries(${APERTURE_EXE_NAME} PRIVATE ${APERTURE_LIB_NAME})

# -------------------------------------------------------

# Unit tests
# ##############################
enable_testing() # we need to enable them at this point
add_subdirectory(test)

# # Benchmarks
# # ##############################
add_subdirectory(bench)

# # Examples
# # ##############################
add_subdirectory(examples)
