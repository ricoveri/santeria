# CMakeLists.txt
# ~~~
# Santería: shaders build file

set(GENHEADER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/glsl_header.py)

# Python executable
if(SANTERIA_PLATFORM_WINDOWS)
    set(S_PYTHON "python")
else()
    set(S_PYTHON "python3")
endif()

# Create a header file from a shader
# #####################################################################
function(generate_shader_header_file SHADER_SOURCE SHADER_HEADER)
    add_custom_command(
        OUTPUT ${SHADER_HEADER}
        COMMAND ${S_PYTHON} ${GENHEADER_SCRIPT} ${SHADER_SOURCE} ${SHADER_HEADER}
        DEPENDS ${SHADER_SOURCE} ${GENHEADER_SCRIPT}
        COMMENT "Generating GLSL shader header: ${SHADER_SOURCE} => ${SHADER_HEADER}")
endfunction()

# Find all shader sources
file(GLOB SHADER_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/shader*)

# Remove all generated shader headers
file(GLOB GENERATED_HEADERS ${CMAKE_CURRENT_SOURCE_DIR}/vk_shader*.h)

foreach(GENERATED_HEADER ${GENERATED_HEADERS})
    file(REMOVE ${GENERATED_HEADER})
endforeach()

foreach(SHADER_SOURCE ${SHADER_SOURCES})
    get_filename_component(SHADER_SOURCE_NAME ${SHADER_SOURCE} NAME)

    string(REPLACE "." "_" SHADER_NAME ${SHADER_SOURCE_NAME})
    set(SHADER_HEADER ${CMAKE_CURRENT_SOURCE_DIR}/vk_${SHADER_NAME}.h)

    generate_shader_header_file(${SHADER_SOURCE} ${SHADER_HEADER})
    list(APPEND SHADER_HEADERS ${SHADER_HEADER})
endforeach()

# Add a custom target to compile all shaders
add_custom_target(generate_shader_headers ALL DEPENDS ${SHADER_HEADERS})
