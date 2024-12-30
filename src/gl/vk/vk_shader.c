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

// clang-format off
#include "aperture/log.h"
#include "aperture/file.h"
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
