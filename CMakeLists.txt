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
project(APERTURE_PROJ_NAME)

# Always export compile_commands.json
# This is useful for clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# C17 as the standard
set(CMAKE_C_STANDARD 17)

# Detect compiler
# ###########################
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    set(APERTURE_COMPILER_CLANG 1)
    set(APERTURE_COMPILER_FLAGS -Weverything -Werror)
else()
    message(FATAL_ERROR "clang is the only compiler supported (compiler id: ${CMAKE_CXX_COMPILER_ID})")
endif()

# Dependencies
# See: vcpkg.json
# ###########################
find_package(sdl2 CONFIG REQUIRED)

# Main library configuration
# -------------------------------------------------------

# Source files
set(APERTURE_SRC_BASE
    src/hello.c
)

# Define the library target
add_library(${APERTURE_LIB_NAME} STATIC
    ${APERTURE_SRC_BASE}
)

# Compiler flags
if(APERTURE_COMPILER_CLANG)
    # using Clang
    target_compile_options(${APERTURE_LIB_NAME} PRIVATE
        ${APERTURE_COMPILER_FLAGS}
    )
endif()

# Libraries and dependencies
target_link_libraries(
    ${APERTURE_LIB_NAME} PRIVATE
    SDL2::SDL2 SDL2::SDL2main)

# -------------------------------------------------------

# Executable configuration
# -------------------------------------------------------

# Define the executable target
add_executable(${APERTURE_EXE_NAME} src/main.c)

# Compiler flags
if(APERTURE_COMPILER_CLANG)
    # using Clang
    target_compile_options(${APERTURE_EXE_NAME} PRIVATE
        ${APERTURE_COMPILER_FLAGS}
    )
endif()

# Link the executable with the library
target_link_libraries(${APERTURE_EXE_NAME} PRIVATE ${APERTURE_LIB_NAME})

# -------------------------------------------------------

# FIXME: enable me when ready
# Unit tests
# ##############################
# enable_testing() # we need to enable them at this point
# add_subdirectory(test)

# # Benchmarks
# # ##############################
# add_subdirectory(perf)

# # Examples
# # ##############################
# add_subdirectory(examples)
