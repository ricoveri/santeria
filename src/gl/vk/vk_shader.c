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
#include "aperture/memory/memory.h"
#include "aperture/pal/pal_time.h"
#include "gl/vk/vk_shader.h"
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
apError ap_vk_shader_loadSpvFromFile(const char* path,
                                     apFileBuffer* file_buffer) {
    // sanity checks
    AP_ASSERT(g_vk_shader_init);
    AP_ASSERT(g_vk_shader_allocator);
    AP_ASSERT(path);
    AP_ASSERT(file_buffer);

    // Load a SPIR-V shader from a file
    return ap_file_read(path, file_buffer, g_vk_shader_allocator);
}

// ---------------------------------------------------------
apError ap_vk_shader_compile(apVkGLSLCompileInput* input,
                             apVkGLSLCompileOutput* output) {
    // sanity checks
    AP_ASSERT(g_vk_shader_init);
    AP_ASSERT(g_vk_shader_allocator);
    AP_ASSERT(input);
    AP_ASSERT(input->source);
    AP_ASSERT(input->source_name);
    AP_ASSERT(input->source_size > 0);
    AP_ASSERT(output);

    // Create a shaderc compiler
    shaderc_compiler_t compiler = shaderc_compiler_initialize();

    // Create a shaderc compile options
    shaderc_compile_options_t options = shaderc_compile_options_initialize();

    // Get shader type
    shaderc_shader_kind shader_kind;
    switch (input->source_type) {
        case AP_VK_SHADER_TYPE_VERTEX:
            shader_kind = shaderc_glsl_vertex_shader;
            break;
        case AP_VK_SHADER_TYPE_FRAGMENT:
            shader_kind = shaderc_glsl_fragment_shader;
            break;
        default:
            AP_RETURN_ERR(AP_ERR_INOP, "invalid shader type");
    }

    AP_LOG_DEBUG(
        "vk: compiling shader: source_name=%s, source_size=%zu, source_type=%s",
        input->source_name, input->source_size,
        input->source_type == AP_VK_SHADER_TYPE_VERTEX ? "vertex" : "fragment");

    // start measuring time
    // get shader compilation time in nanoseconds
    // this is only relevant in debug builds
    // in release builds, this will become unused since
    // AP_LOG_DEBUG will translate to nothing
    // and the compiler will complain about unused variables
#ifdef AP_CONFIG_DEBUG
    apUInt64 comptime_start = ap_time_getTicksNS();
#endif

    // Compile the shader
    shaderc_compilation_result_t result = shaderc_compile_into_spv(
        compiler, input->source, input->source_size, shader_kind,
        input->source_name, "main", options);

    // get shader compilation time in milliseconds
#ifdef AP_CONFIG_DEBUG
    apFloat32 comptime_delta_ms =
        (ap_time_getTicksNS() - comptime_start) / 1000000.0F;
#endif

    // Check if the compilation was successful
    if (shaderc_result_get_compilation_status(result) !=
        shaderc_compilation_status_success) {
        // Compilation failed
        AP_RETURN_ERR(AP_ERR_VK_SHADER_COMPILE, "failed to compile shader: %s",
                      shaderc_result_get_error_message(result));
    }

    // Get the size of the compiled shader
    output->buffer_size = shaderc_result_get_length(result);

    // Allocate memory for the compiled shader
    apError err = ap_mem_malloc(g_vk_shader_allocator, (void**)&output->buffer,
                                output->buffer_size);
    if (err != AP_OK) {
        return err;
    }

    // Copy the compiled shader to the buffer
    AP_MEM_ZERO(output->buffer, output->buffer_size);
    AP_MEM_COPY(output->buffer, shaderc_result_get_bytes(result),
                output->buffer_size);

    // clean up
    shaderc_result_release(result);
    shaderc_compile_options_release(options);
    shaderc_compiler_release(compiler);

    AP_LOG_DEBUG("vk: %s: shader compiled successfully (%.2f ms)",
                 input->source_name, (double)comptime_delta_ms);

    return AP_OK;
}
