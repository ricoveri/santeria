# options.cmake
# ~~~
# aperture: project general configuration

# -------------------------------------------------------
# Options
# -------------------------------------------------------

# Sanitizers (clang)
if(APERTURE_PLATFORM_LINUX)
    option(APERTURE_CLANG_ENABLE_SANITIZER_ADDRESS "Enable AddressSanitizer" OFF)
    option(APERTURE_CLANG_ENABLE_SANITIZER_THREAD "Enable ThreadSanitizer" OFF)
endif()

# PAL options
option(APERTURE_PAL_ENABLE_WINDOW_RESIZE "Enable window resize" OFF)
