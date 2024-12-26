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
 * vk_pipeline.c
 * ---------------
 * Vulkan: Graphics pipeline implementation
 */

// clang-format off
#include "gl/vk/vk.h"
#include "gl/vk/vk_pipeline.h"
// clang-format on

static apMemoryAllocator* g_vk_pipeline_allocator = NULL;  // memory allocator
static apBool g_vk_pipeline_init = false;  // submodule initialized flag

// FIXME: doc me
static struct {
    VkShaderModule vert_module;
    VkShaderModule frag_module;
    apFileBuffer vert_buffer;
    apFileBuffer frag_buffer;
} g_vk_pipeline_shader_info = {0};

// ---------------------------------------------------------
apError ap_vk_pipeline_init(apMemoryAllocator* allocator) {
    // Initialize Vulkan pipeline submodule
    AP_LOG_DEBUG("vk: initializing Vulkan pipeline submodule");

    // Set up the memory allocator
    g_vk_pipeline_allocator = allocator;

    // Set initialized flag
    g_vk_pipeline_init = true;

    return AP_OK;
}

static apError ap_vk_pipeline_loadVertexShader(apFileBuffer* buffer) {
    // Load the vertex shader
    // FIXME: this is a hack, we need to replace this with libshaderc
    // FIXME ASAP: remove this and replace with libshaderc
    // return ap_vk_shader_loadFromFile("build/shaders/shader.vert.spv",
    // buffer);
    return ap_vk_shader_loadFromFile("build/shaders/shader.vert.spv", buffer);
}

static apError ap_vk_pipeline_loadFragmentShader(apFileBuffer* buffer) {
    // Load the fragment shader
    // FIXME: this is a hack, we need to replace this with libshaderc
    // FIXME ASAP: remove this and replace with libshaderc
    return ap_vk_shader_loadFromFile("build/shaders/shader.frag.spv", buffer);
}

// FIXME: move me
// FIXME: doc me
typedef struct apVkPipelineCreateShaderModuleParams {
    const char* code;
    size_t code_size;
    VkShaderModule* shaderModule;
    VkDevice device;
} apVkPipelineCreateShaderModuleParams;

// FIXME: doc me
static apError ap_vk_pipeline_createShaderModule(
    apVkPipelineCreateShaderModuleParams* params) {
    VkShaderModuleCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = params->code_size;
    createInfo.pCode = (uint32_t*)params->code;

    if (vkCreateShaderModule(params->device, &createInfo, NULL,
                             params->shaderModule) != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_CREATE_SHADER_MODULE,
                      "vk: failed to create shader module");
    }

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_pipeline_createGraphicsPipeline(VkDevice device) {
    AP_ASSERT(g_vk_pipeline_init);
    AP_ASSERT(g_vk_pipeline_allocator);

    AP_LOG_DEBUG("vk: creating Vulkan graphics pipeline");

    // 1. Load the shader code
    // --------------------------------
    // Load SPIR-V shader code from file and create shader modules.
    // FIXME: this is a hack, we need to replace this with libshaderc

    // load the vertex shader
    apError err =
        ap_vk_pipeline_loadVertexShader(&g_vk_pipeline_shader_info.vert_buffer);
    if (err != AP_OK) {
        return err;
    }

    // load the fragment shader
    err = ap_vk_pipeline_loadFragmentShader(
        &g_vk_pipeline_shader_info.frag_buffer);
    if (err != AP_OK) {
        return err;
    }

    // 2. Shader module creation
    // --------------------------------
    // Before we can pass the shader code to the pipeline, we have to wrap it in
    // VkShaderModule objects.

    // create the vertex shader module
    err = ap_vk_pipeline_createShaderModule(
        &(apVkPipelineCreateShaderModuleParams){
            .code = g_vk_pipeline_shader_info.vert_buffer.data,
            .code_size = g_vk_pipeline_shader_info.vert_buffer.size,
            .shaderModule = &g_vk_pipeline_shader_info.vert_module,
            .device = device,
        });
    if (err != AP_OK) {
        return err;
    }

    AP_LOG_DEBUG("vk: vertex shader module created");

    // create the fragment shader module
    err = ap_vk_pipeline_createShaderModule(
        &(apVkPipelineCreateShaderModuleParams){
            .code = g_vk_pipeline_shader_info.frag_buffer.data,
            .code_size = g_vk_pipeline_shader_info.frag_buffer.size,
            .shaderModule = &g_vk_pipeline_shader_info.frag_module,
            .device = device,
        });
    if (err != AP_OK) {
        return err;
    }

    AP_LOG_DEBUG("vk: fragment shader module created");

    // 3. Shader stage creation
    // --------------------------------
    // To actually use the shaders we'll need to assign them to a specific
    // pipeline stage through VkPipelineShaderStageCreateInfo structures as part
    // of the actual pipeline creation process.To actually use the shaders we'll
    // need to assign them to a specific pipeline stage through
    // VkPipelineShaderStageCreateInfo structures as part of the actual pipeline
    // creation process.

    // Vertex shader stage
    // --------------------------
    VkPipelineShaderStageCreateInfo vertShaderStageInfo = {0};
    vertShaderStageInfo.sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertShaderStageInfo.module = g_vk_pipeline_shader_info.vert_module;
    vertShaderStageInfo.pName = "main";  // entry point of the shader

    // Fragment shader stage
    // --------------------------
    VkPipelineShaderStageCreateInfo fragShaderStageInfo = {0};
    fragShaderStageInfo.sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragShaderStageInfo.module = g_vk_pipeline_shader_info.frag_module;
    fragShaderStageInfo.pName = "main";  // entry point of the shader

    // apparently, we need to create an array of VkPipelineShaderStageCreateInfo
    // structures to pass them to the
    // VkGraphicsPipelineCreateInfo::pStages field
    VkPipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo,
                                                      fragShaderStageInfo};

    AP_LOG_DEBUG("vk: graphics pipeline created successfully");

    return AP_OK;
}

// ---------------------------------------------------------
void ap_vk_pipeline_shutDown(VkDevice device) {
    // Shutdown Vulkan pipeline submodule
    AP_LOG_DEBUG("vk: shutting down Vulkan pipeline submodule");

    // Destroy the shader modules
    if (g_vk_pipeline_shader_info.vert_module != VK_NULL_HANDLE) {
        vkDestroyShaderModule(device, g_vk_pipeline_shader_info.vert_module,
                              NULL);
    }

    if (g_vk_pipeline_shader_info.frag_module != VK_NULL_HANDLE) {
        vkDestroyShaderModule(device, g_vk_pipeline_shader_info.frag_module,
                              NULL);
    }

    // Free the shader buffers
    AP_MEM_FREE(g_vk_pipeline_allocator,
                g_vk_pipeline_shader_info.vert_buffer.data);
    AP_MEM_FREE(g_vk_pipeline_allocator,
                g_vk_pipeline_shader_info.frag_buffer.data);

    // Reset memory allocator
    g_vk_pipeline_allocator = NULL;

    // Reset initialized flag
    g_vk_pipeline_init = false;
}
