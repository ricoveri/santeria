# config.cmake
# ~~~
# Santería: project general configuration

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
