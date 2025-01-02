/*
 * Aperture - A simple game engine in C
 * (c) 2024+ Alejandro Ricoveri

 * This software is provided 'as-is', without any express or implied
 * warranty. In no event will the authors be held liable for any damages
 * arising from the use of this software.
 *
 * Permission is granted to anyone to use this software for any purpose,
 * including commercial applications, and to alter it and redistribute it
 * freely, subject to the following restrictions:
 *
 * 1. The origin of this software must not be misrepresented; you must not
 *    claim that you wrote the original software. If you use this software
 *    in a product, an acknowledgment in the product documentation would be
 *    appreciated but is not required.
 * 2. Altered source versions must be plainly marked as such, and must not be
 *    misrepresented as being the original software.
 * 3. This notice may not be removed or altered from any source distribution.
 */

/*
 * vk_shader.h
 * ---------------
 * Vulkan: Graphics pipeline implementation
 * ---------------
 * Ownership:
 * - None
 */

#ifndef AP_VK_SHADER_H
#define AP_VK_SHADER_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
// clang-format on

/**
 * @brief Initializes the Vulkan shader submodule.
 *
 * This function initializes the Vulkan shader submodule, setting up the
 * memory allocator for the submodule.
 *
 * @param allocator The memory allocator to use for the shader submodule.
 * @return An error code indicating the success or failure of the operation.
 */
apError ap_vk_shader_init(apMemoryAllocator* allocator);

/**
 * @brief Shuts down the Vulkan shader submodule.
 *
 * This function shuts down the Vulkan shader submodule, releasing any
 * resources associated with the submodule.
 */
void ap_vk_shader_shutDown(void);

/**
 * @brief Loads a SPIR-V Vulkan shader from a file.
 *
 * This function reads the contents of a file specified by the given path
 * and loads it into the provided apFileBuffer structure.
 *
 * @param path The path to the SPIR-V shader file to be loaded.
 * @param buffer A pointer to an apFileBuffer structure where the file contents
 * will be stored.
 * @return An apError code indicating the success or failure of the operation.
 */
apError ap_vk_shader_loadSpvFromFile(const char* path, apFileBuffer* buffer);

/**
 * @enum apVkShaderType
 * @brief Enumerates the types of Vulkan shaders.
 *
 * This enumeration defines the different types of shaders that can be used
 * in a Vulkan graphics pipeline.
 *
 * @var AP_VK_SHADER_TYPE_VERTEX
 * Represents a vertex shader.
 *
 * @var AP_VK_SHADER_TYPE_FRAGMENT
 * Represents a fragment shader.
 */
typedef enum {
    AP_VK_SHADER_TYPE_VERTEX,
    AP_VK_SHADER_TYPE_FRAGMENT,
} apVkShaderType;

/**
 * @struct apVkGLSLCompileInput
 * @brief Structure to hold input data for compiling a GLSL shader.
 *
 * This structure contains the necessary information to compile a GLSL shader,
 * including the source code, the name of the shader, the size of the source
 * code, and the type of the shader.
 *
 * @var apVkGLSLCompileInput::source
 * GLSL source code.
 *
 * @var apVkGLSLCompileInput::source_name
 * Name of the shader.
 *
 * @var apVkGLSLCompileInput::source_size
 * Size of the source code in bytes.
 *
 * @var apVkGLSLCompileInput::source_type
 * Type of the shader (e.g., vertex, fragment).
 */
typedef struct {
    const char* source;          // GLSL source code
    const char* source_name;     // shader name
    size_t source_size;          // size of the source code (in bytes)
    apVkShaderType source_type;  // shader type
} apVkGLSLCompileInput;

/**
 * @struct apVkGLSLCompileOutput
 * @brief Structure to hold the output of a GLSL to SPIR-V compilation.
 *
 * This structure contains the buffer that holds the compiled SPIR-V code
 * and the size of this buffer.
 *
 * @var apVkGLSLCompileOutput::buffer
 * SPIR-V output buffer.
 *
 * @var apVkGLSLCompileOutput::buffer_size
 * Size of the SPIR-V output buffer.
 */
typedef struct {
    char* buffer;        // SPIR-V output buffer
    size_t buffer_size;  // size of the SPIR-V output buffer
} apVkGLSLCompileOutput;

/**
 * @brief Compiles a Vulkan GLSL shader.
 *
 * This function takes in GLSL shader source code and compiles it into a format
 * suitable for use with Vulkan. The input and output parameters are used to
 * pass the source code and receive the compiled shader, respectively.
 *
 * @param input A pointer to an apVkGLSLCompileInput structure containing the
 *              GLSL source code and other compilation parameters.
 * @param output A pointer to an apVkGLSLCompileOutput structure that will be
 *               filled with the compiled shader and any compilation results.
 * The buffer contained within this structure must be deallocated by the caller.
 * @return An apError code indicating the success or failure of the compilation
 *         process.
 */
apError ap_vk_shader_compile(apVkGLSLCompileInput* input,
                             apVkGLSLCompileOutput* output);

#endif  // !AP_VK_SHADER_H
