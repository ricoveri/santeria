# compiler.cmake
# ~~~
# aperture: compiler configuration

# C17 as the standard
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# clang minimum version
set(APERTURE_COMPILER_CLANG_MIN_VERSION "18.1")

# Detect compiler
# ###########################
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    set(APERTURE_COMPILER_CLANG 1)
    message(STATUS "clang compiler detected")
    message(STATUS "compiler version: ${CMAKE_C_COMPILER_VERSION}")

    # Check the compiler version
    if(CMAKE_C_COMPILER_VERSION VERSION_LESS APERTURE_COMPILER_CLANG_MIN_VERSION)
        message(FATAL_ERROR "clang version must be at least ${APERTURE_COMPILER_CLANG_MIN_VERSION}")
    endif()

    # Always export compile_commands.json
    # This is useful for clangd
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
else()
    message(FATAL_ERROR "clang is the only compiler supported (compiler id: ${CMAKE_CXX_COMPILER_ID})")
endif()

# Disable sanitizers on Windows
# see: https://clang.llvm.org/docs/AddressSanitizer.html
# see: https://github.com/google/sanitizers/wiki/AddressSanitizerWindowsPort
if(APERTURE_PLATFORM_WINDOWS)
    message(WARNING "Sanitizers are not supported on Windows, thus, they will be disabled")
    set(APERTURE_SANITIZE_ADDRESS OFF)
endif()

# -------------------------------------------------------
# Utility functions
# -------------------------------------------------------

# Function to set compiler flags for a given target.
#
# This function sets the necessary compiler flags for the specified target.
#
# Parameters:
# target - The name of the target for which to set the compiler flags.
function(Aperture_SetCompilerFlags target)
    # using Clang
    # see: https://clang.llvm.org/docs/UsersManual.html
    # -Weverythin gives all warnings, but it's been problematic
    # see: https://clang.llvm.org/docs/UsersManual.html#enabling-all-diagnostics
    SET(APERTURE_CC_FLAGS
        -Wall # Enable all warnings
        -Wextra # Enable extra warnings
        -Werror # Treat warning as errors (strict mode from now on)
    )

    # Sanitizers
    # ------------------------------
    if(APERTURE_SANITIZE_ADDRESS STREQUAL "ON")
        SET(APERTURE_CC_FLAGS ${APERTURE_CC_FLAGS}

            -fsanitize=address,thread # sanitizers

            # To get nicer stack traces in error messages add -fno-omit-frame-pointer
            -fno-omit-frame-pointer
        )
    endif()

    # Apply the compiler flags
    target_compile_options(${target} PRIVATE ${APERTURE_CC_FLAGS})
endfunction()

# Function: Aperture_SetLinkerFlags
# Sets linker flags for the specified target based on the build type.
#
# Parameters:
# target - The target to which the linker flags will be applied.
#
# Details:
# - If the build type is "Debug", the AddressSanitizer flag (-fsanitize=address) is added.
# - The linker flags are applied as PUBLIC, meaning they will also be applied to any targets that link against the specified target.
#
# References:
# - Clang Users Manual: https://clang.llvm.org/docs/UsersManual.html
function(Aperture_SetLinkerFlags target)
    SET(APERTURE_LD_FLAGS)

    # Sanitizers
    # ------------------------------
    if(APERTURE_SANITIZE_ADDRESS STREQUAL "ON")
        SET(APERTURE_LD_FLAGS ${APERTURE_LD_FLAGS}
            -fsanitize=address,thread # AddressSanitizer
        )
    endif()

    # Apply the linker flags
    # These are set to PUBLIC so that they are also applied to any targets that link against
    target_link_options(${target} PUBLIC ${APERTURE_LD_FLAGS})
endfunction() #
