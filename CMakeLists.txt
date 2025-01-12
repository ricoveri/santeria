# CMakeLists.txt
# ~~~
# Santería: root build file

# -------------------------------------------------------
# Essentials
# -------------------------------------------------------
cmake_minimum_required(VERSION 3.24)
set(S_PROJ aperture)
set(S_LIB "${S_PROJ}_core")
set(S_EXE "${S_PROJ}")

# Project name
project(${S_PROJ} VERSION 0.0.0 LANGUAGES C)

# Include platform-specific configurations
include(cmake/platform.cmake)

# Include CMake options
include(cmake/options.cmake)

# Include the compiler configuration
include(cmake/compiler.cmake)

# General configuration
include(cmake/config.cmake)

# Dependencies
include(cmake/deps.cmake)

# -------------------------------------------------------
# Core library configuration
# -------------------------------------------------------

# Source files
file(GLOB_RECURSE S_SRC_BASE src/*.c)
list(REMOVE_ITEM S_SRC_BASE ${CMAKE_CURRENT_SOURCE_DIR}/src/sys/unix/main.c) # remove main.c since it's not part of the library but part of the executable
list(REMOVE_ITEM S_SRC_BASE ${CMAKE_CURRENT_SOURCE_DIR}/src/sys/win32/main.c) # remove main.c since it's not part of the library but part of the executable

# Define the library target
add_library(${S_LIB} STATIC
    ${S_SRC_BASE}
)

# Compiler and linker flags
Aperture_SetCompilerFlags(${S_LIB})
Aperture_SetLinkerFlags(${S_LIB})

# Include directories
target_include_directories(${S_LIB} PRIVATE src include)

# GLSL shaders: Vulkan
# ###########################
# Ensure shaders are compiled before building the executable
add_subdirectory(src/gl/vk/shaders)
add_dependencies(${S_LIB} generate_shader_headers)

# Libraries and dependencies
target_link_libraries(
    ${S_LIB} PRIVATE ${S_DEPS})

# -------------------------------------------------------
# Executable configuration
# -------------------------------------------------------

# Define the executable target
if(SANTERIA_PLATFORM_WINDOWS)
    # In a normal world, everything would use the same main.c file
    # but Windows is a bit special
    add_executable(${S_EXE} WIN32 src/sys/win32/main.c)
else()
    add_executable(${S_EXE} src/sys/unix/main.c)
endif()

# Compiler and linker flags
Aperture_SetCompilerFlags(${S_EXE})
Aperture_SetLinkerFlags(${S_EXE})

# Include directories
target_include_directories(${S_EXE} PRIVATE src include)

# Link the executable with the library
target_link_libraries(${S_EXE} PRIVATE ${S_LIB})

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
