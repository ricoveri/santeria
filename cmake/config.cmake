# config.cmake
# ~~~
# aperture: project general configuration

# -------------------------------------------------------
# Options
# -------------------------------------------------------

# Sanitizers (clang)
option(APERTURE_SANITIZE_ADDRESS "Enable AddressSanitizer" OFF)

# Disable sanitizers on Windows
# see: https://clang.llvm.org/docs/AddressSanitizer.html
# see: https://github.com/google/sanitizers/wiki/AddressSanitizerWindowsPort
if(APERTURE_PLATFORM_WINDOWS)
    message(WARNING "Sanitizers are not supported on Windows, thus, they will be disabled")
    set(APERTURE_SANITIZE_ADDRESS OFF)
endif()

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
