# options.cmake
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
