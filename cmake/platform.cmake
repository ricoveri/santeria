# platform.cmake
# ~~~
# Santería: platform configuration

# -------------------------------------------------------
# Platform (OS)
# -------------------------------------------------------
# Supported platforms: Windows and Linux
if(WIN32)
    set(SANTERIA_PLATFORM_WINDOWS 1)
elseif(UNIX AND NOT APPLE)
    set(SANTERIA_PLATFORM_LINUX 1)
else()
    message(FATAL_ERROR "unsupported platform")
endif()

# -------------------------------------------------------
# Architecture
# -------------------------------------------------------
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(SANTERIA_ARCH_X64 1)
else()
    message(FATAL_ERROR "unsupported architecture: only 64-bit is supported")
endif()
