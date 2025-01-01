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
 * vk_shader.c
 * ---------------
 * Vulkan: Shaders management
 */

#include <shaderc/shaderc.h>

// clang-format off
#include "aperture/log.h"
#include "aperture/file.h"
#include "gl/vk/vk_shader.h"
#include "aperture/memory/memory.h"
// clang-format on

static apMemoryAllocator* g_vk_shader_allocator = NULL;  // memory allocator
static apBool g_vk_shader_init = false;  // submodule initialized flag

// ---------------------------------------------------------
apError ap_vk_shader_init(apMemoryAllocator* allocator) {
    // Initialize Vulkan shader submodule
    AP_LOG_DEBUG("vk: initializing Vulkan shader submodule");

    // Set up the memory allocator
    g_vk_shader_allocator = allocator;

    // Set initialized flag
    g_vk_shader_init = true;

    return AP_OK;
}

// ---------------------------------------------------------
void ap_vk_shader_shutDown(void) {
    // Shutdown Vulkan shader submodule
    AP_LOG_DEBUG("vk: shutting down Vulkan shader submodule");

    // Reset memory allocator
    g_vk_shader_allocator = NULL;

    // Reset initialized flag
    g_vk_shader_init = false;
}

// ---------------------------------------------------------
apError ap_vk_shader_loadFromFile(const char* path, apFileBuffer* file_buffer) {
    // sanity checks
    AP_ASSERT(g_vk_shader_init);
    AP_ASSERT(g_vk_shader_allocator);
    AP_ASSERT(path);
    AP_ASSERT(file_buffer);

    // Load a SPIR-V shader from a file
    // FIXME: this is a hack, we need to replace this with libshaderc

    return ap_file_read(path, file_buffer, g_vk_shader_allocator);
}

// ---------------------------------------------------------
apError ap_vk_shader_compile(apVkGLSLCompileParams* params) {
    // sanity checks
    AP_ASSERT(g_vk_shader_init);
    AP_ASSERT(g_vk_shader_allocator);
    AP_ASSERT(params);
    AP_ASSERT(params->source);
    AP_ASSERT(params->dest_buffer);
    AP_ASSERT(params->source_name);

    // Create a shaderc compiler
    shaderc_compiler_t compiler = shaderc_compiler_initialize();

    // Create a shaderc compile options
    shaderc_compile_options_t options = shaderc_compile_options_initialize();

    // Get shader type
    shaderc_shader_kind shader_kind;
    switch (params->source_type) {
        case AP_VK_SHADER_VERTEX:
            shader_kind = shaderc_glsl_vertex_shader;
            break;
        case AP_VK_SHADER_FRAGMENT:
            shader_kind = shaderc_glsl_fragment_shader;
            break;
        default:
            AP_RETURN_ERR(AP_ERR_INOP, "invalid shader type");
    }

    AP_LOG_DEBUG(
        "vk: compiling shader: source_size=%zu, source_type=%s",
        params->source_size,
        params->source_type == AP_VK_SHADER_VERTEX ? "vertex" : "fragment");

    // Compile the shader
    shaderc_compilation_result_t result = shaderc_compile_into_spv(
        compiler, params->source, params->source_size, shader_kind,
        params->source_name, "main", options);

    apError err = AP_OK;

    // Check if the compilation was successful
    if (shaderc_result_get_compilation_status(result) !=
        shaderc_compilation_status_success) {
        // Compilation failed
        err = AP_ERR_VK_SHADER_COMPILE;
    }

    // Get the size of the compiled shader
    params->dest_size = shaderc_result_get_length(result);

    // Allocate memory for the compiled shader
    err = ap_mem_malloc(g_vk_shader_allocator, (void**)&params->dest_buffer,
                        params->dest_size);
    if (err != AP_OK) {
        return err;
    }

    // Copy the compiled shader to the buffer
    AP_MEM_COPY(params->dest_buffer, shaderc_result_get_bytes(result),
                params->dest_size);

    // clean up
    shaderc_compile_options_release(options);
    shaderc_compiler_release(compiler);

    if (err != AP_OK) {
        AP_RETURN_ERR(err, "failed to compile shader");
    }

    AP_LOG_DEBUG("vk: shader compiled successfully");
    return AP_OK;
}
