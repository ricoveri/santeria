# compiler.cmake
# ~~~
# Santería: compiler configuration

# C17 as the standard
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# clang minimum version
set(SANTERIA_COMPILER_CLANG_MIN_VERSION "18.1")

# Detect compiler
# ###########################
if(CMAKE_C_COMPILER_ID MATCHES "Clang")
    set(SANTERIA_COMPILER_CLANG 1)
    message(STATUS "clang compiler detected")
    message(STATUS "compiler version: ${CMAKE_C_COMPILER_VERSION}")

    # Check the compiler version
    if(CMAKE_C_COMPILER_VERSION VERSION_LESS SANTERIA_COMPILER_CLANG_MIN_VERSION)
        message(FATAL_ERROR "clang version must be at least ${SANTERIA_COMPILER_CLANG_MIN_VERSION}")
    endif()

    # Always export compile_commands.json
    # This is useful for clangd
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
else()
    message(FATAL_ERROR "clang is the only compiler supported (compiler id: ${CMAKE_CXX_COMPILER_ID})")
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
function(S_CC_SetFlags target)
    # using Clang
    # see: https://clang.llvm.org/docs/UsersManual.html
    # -Weverythin gives all warnings, but it's been problematic
    # see: https://clang.llvm.org/docs/UsersManual.html#enabling-all-diagnostics
    SET(S_CC_FLAGS
        -Wall # Enable all warnings
        -Wextra # Enable extra warnings
        -Werror # Treat warning as errors (strict mode from now on)
    )

    # Sanitizers
    # ------------------------------

    # address sanitizer
    if(SANTERIA_CLANG_ENABLE_SANITIZER_ADDRESS STREQUAL "ON")
        set(SANTERIA_SANITIZERS_ENABLED 1)
        list(APPEND S_CC_FLAGS ${S_CC_FLAGS}
            -fsanitize=address # AddressSanitizer
        )
    endif()

    # thread sanitizer
    if(SANTERIA_CLANG_ENABLE_SANITIZER_THREAD STREQUAL "ON")
        set(SANTERIA_SANITIZERS_ENABLED 1)
        list(APPEND S_CC_FLAGS ${S_CC_FLAGS}
            -fsanitize=thread # ThreadSanitizer
        )
    endif()

    if(SANTERIA_SANITIZERS_ENABLED)
        LIST(APPEND S_CC_FLAGS

            # To get nicer stack traces in error messages add -fno-omit-frame-pointer
            -fno-omit-frame-pointer
        )
    endif()

    # Apply the compiler flags
    target_compile_options(${target} PRIVATE ${S_CC_FLAGS})
endfunction()

# Function: S_LD_SetFlags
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
function(S_LD_SetFlags target)
    SET(S_LD_FLAGS)

    # Disable LNK4099 on Windows
    if(SANTERIA_PLATFORM_WINDOWS)
        # Disable LNK4099: PDB 'filename' was not found with 'objectfile' or at 'exepath'; linking object as if no debug info
        # This tells the linker to ignore the warning LNK4099
        # see: https://clang.llvm.org/docs/ClangCommandLineReference.html#cmdoption-clang-Wl-arg-arg2-...
        set(S_LD_FLAGS ${S_LD_FLAGS}
            -Wl,/ignore:4099
        )
    endif()

    # Sanitizers
    # ------------------------------
    if(SANTERIA_CLANG_ENABLE_SANITIZER_ADDRESS STREQUAL "ON")
        SET(S_LD_FLAGS ${S_LD_FLAGS}
            -fsanitize=address # AddressSanitizer
        )
    endif()

    if(SANTERIA_CLANG_ENABLE_SANITIZER_THREAD STREQUAL "ON")
        SET(S_LD_FLAGS ${S_LD_FLAGS}
            -fsanitize=thread # ThreadSanitizer
        )
    endif()

    # Apply the linker flags
    # These are set to PUBLIC so that they are also applied to any targets that link against
    target_link_options(${target} PUBLIC ${S_LD_FLAGS})
endfunction() #

# -------------------------------------------------------
# Standard C library checks
# -------------------------------------------------------

# Check for whether strncpy_s is available
# Function to check for the availability of a function in the standard C library.
#
# This function attempts to compile a small test program to determine if the specified function is available.
#
# Parameters:
# func_name - The name of the function to check for availability.
function(S_CC_CheckAvailability func_name)
    try_compile(
        SN_HAS_${func_name}
        ${CMAKE_BINARY_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/cmake/checks/has_${func_name}.c
        C_STANDARD 17
        C_STANDARD_REQUIRED ON
        OUTPUT_VARIABLE SN_HAS_${func_name}
    )
endfunction()

S_CC_CheckAvailability(strncpy_s) # Check for strncpy_s
S_CC_CheckAvailability(fopen_s) # Check for fopen_s
