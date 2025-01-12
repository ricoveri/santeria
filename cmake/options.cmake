# options.cmake
# ~~~
# aperture: project general configuration

# -------------------------------------------------------
# Options
# -------------------------------------------------------

# Sanitizers (clang)
if(SANTERIA_PLATFORM_LINUX)
    option(SANTERIA_CLANG_ENABLE_SANITIZER_ADDRESS "Enable AddressSanitizer" OFF)
    option(SANTERIA_CLANG_ENABLE_SANITIZER_THREAD "Enable ThreadSanitizer" OFF)
endif()

# PAL options
option(SANTERIA_PAL_ENABLE_WINDOW_RESIZE "Enable window resize" OFF)
