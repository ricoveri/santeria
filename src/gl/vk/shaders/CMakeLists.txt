# CMakeLists.txt
# ~~~
# aperture: shaders build file

# Compile a shader using glslc
# #####################################################################
function(compile_shader SHADER_SOURCE SHADER_BINARY)
    add_custom_command(
        OUTPUT ${SHADER_BINARY}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/shaders

        # Compile the shader
        COMMAND glslc ${SHADER_SOURCE} -o ${SHADER_BINARY}
        DEPENDS ${SHADER_SOURCE}
        COMMENT "[glslc] compiling shader: ${SHADER_SOURCE}"
        VERBATIM
    )
endfunction()

# Find all shader sources
file(GLOB SHADER_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/shader*)

# Compile each shader
# - The compiled shaders are stored in the build directory
foreach(SHADER_SOURCE ${SHADER_SOURCES})
    cmake_path(GET SHADER_SOURCE FILENAME SHADER_NAME)
    set(SHADER_BINARY ${CMAKE_BINARY_DIR}/shaders/${SHADER_NAME}.spv)

    compile_shader(${SHADER_SOURCE} ${SHADER_BINARY})
    list(APPEND SHADER_BINARIES ${SHADER_BINARY})
endforeach()

# Add a custom target to compile all shaders
add_custom_target(compile_shaders ALL DEPENDS ${SHADER_BINARIES})
