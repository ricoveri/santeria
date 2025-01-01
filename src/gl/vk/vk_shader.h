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
apError ap_vk_shader_loadFromFile(const char* path, apFileBuffer* buffer);

// FIXME: doc me
typedef enum {
    AP_VK_SHADER_VERTEX,
    AP_VK_SHADER_FRAGMENT,
} apVkShaderType;

typedef struct {
    const char* source;          // GLSL source code
    const char* source_name;     // shader name
    size_t source_size;          // size of the source code (in bytes)
    apVkShaderType source_type;  // shader type
    char* dest_buffer;           // SPIR-V output buffer
    size_t dest_size;            // size of the SPIR-V output buffer
} apVkGLSLCompileParams;

/**
 * @brief Compile a GLSL shader from a string.
 *
 * This function takes parameters encapsulated in an `apVkLoadFromStringParams`
 * structure and compiles a GLSL shader to SPIR-V from the provided string. The
 * resulting SPIR-V code is stored in the `buffer` field of the
 *`apVkLoadFromStringParams`
 *
 * @param params A pointer to an `apVkLoadFromStringParams` structure containing
 * the parameters required to load the shader.
 * @return An `apError` code indicating the success or failure of the shader
 *loading operation.
 */
apError ap_vk_shader_compile(apVkGLSLCompileParams* params);

#endif  // !AP_VK_SHADER_H
