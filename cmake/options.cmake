# options.cmake
# ~~~
# aperture: project general configuration

# -------------------------------------------------------
# Options
# -------------------------------------------------------

# Sanitizers (clang)
if(APERTURE_PLATFORM_LINUX)
    option(APERTURE_SANITIZER_ADDRESS "Enable AddressSanitizer" OFF)
    option(APERTURE_SANITIZER_THREAD "Enable ThreadSanitizer" OFF)
endif()
