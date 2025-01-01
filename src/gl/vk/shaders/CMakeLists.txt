# CMakeLists.txt
# ~~~
# aperture: shaders build file

set(GENHEADER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/gen_header.py)

# Create a header file from a shader
# #####################################################################
function(generate_shader_header_file SHADER_SOURCE SHADER_HEADER)
    add_custom_command(
        OUTPUT ${SHADER_HEADER}
        COMMAND python ${GENHEADER_SCRIPT} ${SHADER_SOURCE} ${SHADER_HEADER}
        COMMENT "Generating GLSL shader header: ${SHADER_SOURCE} => ${SHADER_HEADER}")
endfunction()

# Find all shader sources
file(GLOB SHADER_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/shader*)

foreach(SHADER_SOURCE ${SHADER_SOURCES})
    string(REPLACE "." "_" SHADER_NAME ${SHADER_SOURCE})
    set(SHADER_HEADER ${SHADER_NAME}.h)

    generate_shader_header_file(${SHADER_SOURCE} ${SHADER_HEADER})
    list(APPEND SHADER_HEADERS ${SHADER_HEADER})
endforeach()

# Add a custom target to compile all shaders
add_custom_target(generate_shader_headers ALL DEPENDS ${SHADER_HEADERS})
