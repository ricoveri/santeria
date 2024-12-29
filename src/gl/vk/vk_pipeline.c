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
static VkPipelineLayout g_vk_pipeline_layout =
    VK_NULL_HANDLE;                                // pipeline layout
static VkPipeline g_vk_pipeline = VK_NULL_HANDLE;  // graphics pipeline
static VkRenderPass g_vk_pipeline_renderPass = VK_NULL_HANDLE;  // render pass

// FIXME: move framebuffers to a separate submodule
static VkFramebuffer* g_vk_pipeline_framebuffers;     // the framebuffers
static apUInt32 g_vk_pipeline_framebuffer_count = 0;  // number of framebuffers

/**
 * @brief Structure to hold Vulkan pipeline shader information.
 *
 * This structure contains the Vulkan shader modules and file buffers
 * for the vertex and fragment shaders used in the Vulkan pipeline.
 */
static struct {
    VkShaderModule vert_module;  // vertex shader module
    VkShaderModule frag_module;  // fragment shader module
    apFileBuffer vert_buffer;    // vertex shader code buffer
    apFileBuffer frag_buffer;    // fragment shader code buffer
} g_vk_pipeline_shader_info = {0};

/**
 * @brief Parameters for creating a Vulkan shader module.
 *
 * This structure contains the necessary parameters to create a Vulkan shader
 * module.
 *
 * @param code Pointer to the shader code.
 * @param code_size Size of the shader code in bytes.
 * @param shaderModule Pointer to the VkShaderModule that will be created.
 * @param device The Vulkan device to be used for creating the shader module.
 */
typedef struct apVkPipelineCreateShaderModuleParams {
    const char* code;              // shader code
    size_t code_size;              // shader code size
    VkShaderModule* shaderModule;  // shader module
    VkDevice device;               // Vulkan device
} apVkPipelineCreateShaderModuleParams;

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
    return ap_vk_shader_loadFromFile("build/shaders/shader.vert.spv", buffer);
}

static apError ap_vk_pipeline_loadFragmentShader(apFileBuffer* buffer) {
    // Load the fragment shader
    // FIXME: this is a hack, we need to replace this with libshaderc
    // FIXME ASAP: remove this and replace with libshaderc
    return ap_vk_shader_loadFromFile("build/shaders/shader.frag.spv", buffer);
}

/**
 * @brief Creates a Vulkan shader module.
 *
 * This function initializes a Vulkan shader module using the provided
 * parameters.
 *
 * @param params A pointer to a structure containing the parameters for creating
 * the shader module.
 *               - device: The Vulkan device to use for creating the shader
 * module.
 *               - code_size: The size of the shader code.
 *               - code: A pointer to the shader code.
 *               - shaderModule: A pointer to the VkShaderModule handle that
 * will be created.
 *
 * @return Returns AP_OK on success, or an appropriate error code on failure.
 */
static apError ap_vk_pipeline_createShaderModule(
    apVkPipelineCreateShaderModuleParams* params) {
    VkShaderModuleCreateInfo createInfo = {0};
    createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    createInfo.codeSize = params->code_size;
    createInfo.pCode = (uint32_t*)params->code;

    if (vkCreateShaderModule(params->device, &createInfo, NULL,
                             params->shaderModule) != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_SHADER_MODULE_CREATE,
                      "vk: failed to create shader module");
    }

    return AP_OK;
}

/**
 * @brief Creates a Vulkan render pass.
 *
 * This function initializes a Vulkan render pass object using the provided
 * device, render pass handle, and swap chain image format.
 *
 * @param device The Vulkan device to use for creating the render pass.
 * @param renderPass A pointer to a VkRenderPass handle where the created render
 * pass will be stored.
 * @param swapChainImageFormat The format of the swap chain images.
 * @return apError An error code indicating the success or failure of the render
 * pass creation.
 */
static apError ap_vk_pipeline_createRenderPass(VkDevice device,
                                               VkRenderPass* renderPass,
                                               VkFormat swapChainImageFormat) {
    // 1. set up framebuffer attachments
    // --------------------------------
    VkAttachmentDescription colorAttachment = {0};

    // The format of the color attachment should match the format of the swap
    // chain images, and we're not doing anything with multisampling yet, so
    // we'll stick to 1 sample.
    colorAttachment.format = swapChainImageFormat;
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;

    // The loadOp and storeOp determine what to do with the data in the
    // attachment before rendering and after rendering. In this case, we clear
    // the values to a constant at the start.
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;

    // The stencilLoadOp and stencilStoreOp are similar, but for the stencil
    // buffer.
    // We're not using it, so we don't care about these.
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;

    // layouts are used for color and depth data, but we're not doing anything
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    // 2. set up subpasses
    // --------------------------------

    // The subpass references the attachment by index, so we need to specify
    // which attachment to reference by its index in this array.
    VkAttachmentReference colorAttachmentRef = {0};
    colorAttachmentRef.attachment = 0;
    colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    // The subpass itself is defined next.
    VkSubpassDescription subpass = {0};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;

    // The index of the attachment in this array is directly referenced from the
    // fragment shader with the layout(location = 0) out vec4 outColor
    // (see: shader.frag)
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorAttachmentRef;

    // 3. Create the render pass
    // --------------------------------

    // This comes straight from the Vulkan tutorial:
    //
    // Remember that the subpasses in a render pass automatically take care of
    // image layout transitions. These transitions are controlled by subpass
    // dependencies, which specify memory and execution dependencies between
    // subpasses. We have only a single subpass right now, but the operations
    // right before and right after this subpass also count as implicit
    // "subpasses".
    //
    // There are two built-in dependencies that take care of the transition at
    // the start of the render pass and at the end of the render pass, but the
    // former does not occur at the right time. It assumes that the transition
    // occurs at the start of the pipeline, but we haven't acquired the image
    // yet at that point! There are two ways to deal with this problem. We could
    // change the waitStages for the imageAvailableSemaphore to
    // VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT to ensure that the render passes don't
    // begin until the image is available, or we can make the render pass wait
    // for the VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT stage. I've decided
    // to go with the second option here, because it's a good excuse to have a
    // look at subpass dependencies and how they work.
    //
    VkSubpassDependency dependency = {0};

    // The first two fields specify the indices of the dependency and the
    // dependent subpass.
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;

    // The next two fields specify the operations to wait on and the stages
    // in which these operations occur. We need to wait for the swap chain
    // to finish reading from the image before we can access it.
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.srcAccessMask = 0;

    // The operations that should wait on this are in the color attachment
    // stage and involve the color attachment of the framebuffer
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo renderPassInfo = {0};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassInfo.attachmentCount = 1;
    renderPassInfo.pAttachments = &colorAttachment;
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpass;
    renderPassInfo.dependencyCount = 1;
    renderPassInfo.pDependencies = &dependency;

    if (vkCreateRenderPass(device, &renderPassInfo, NULL, renderPass) !=
        VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_PIPELINE_RENDERPASS_CREATE,
                      "vk: failed to create render pass");
    }

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_pipeline_createGraphicsPipeline(VkDevice device,
                                              VkExtent2D swapChainExtent,
                                              VkFormat swapChainImageFormat) {
    AP_ASSERT(g_vk_pipeline_init);
    AP_ASSERT(g_vk_pipeline_allocator);
    AP_ASSERT(device != VK_NULL_HANDLE);
    AP_ASSERT(swapChainExtent.width > 0);
    AP_ASSERT(swapChainExtent.height > 0);
    AP_ASSERT(swapChainImageFormat != VK_FORMAT_UNDEFINED);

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

    // 4. Dynamic state creation
    // --------------------------------
    // We need to specify the dynamic states that we'll be using with the
    // pipeline. This is done by creating a VkPipelineDynamicStateCreateInfo
    // structure and passing it to the
    // VkGraphicsPipelineCreateInfo::pDynamicState field.
    // While most of the pipeline state needs to be baked into the pipeline
    // state, a limited amount of the state can actually be changed without
    // recreating the pipeline at draw time.
    // This will allow us to change the viewport size dynamically.
    VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT,
                                      VK_DYNAMIC_STATE_SCISSOR};

    VkPipelineDynamicStateCreateInfo dynamicState = {0};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    // 5. Vertex input set up
    // --------------------------------
    // The next step is to specify the format of the vertex data that will be
    // passed to the vertex shader. This is done through the
    // VkPipelineVertexInputStateCreateInfo structure.

    VkPipelineVertexInputStateCreateInfo vertexInputInfo = {0};
    vertexInputInfo.sType =
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 0;
    vertexInputInfo.pVertexBindingDescriptions = NULL;  // Optional
    vertexInputInfo.vertexAttributeDescriptionCount = 0;
    vertexInputInfo.pVertexAttributeDescriptions = NULL;  // Optional

    // 6. Input assembly set up
    // --------------------------------
    // The next step is to specify what kind of geometry will be drawn from the
    // vertices and if primitive restart should be enabled. This is specified in
    // the VkPipelineInputAssemblyStateCreateInfo structure.

    VkPipelineInputAssemblyStateCreateInfo inputAssembly = {0};
    inputAssembly.sType =
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    // 7. Viewport and scissor set up
    // --------------------------------
    // The next step is to set up the viewport and scissor rectangle. This is
    // done through the VkPipelineViewportStateCreateInfo structure.

    // viewport:
    // --------------------------
    // This is used to specify the region of the framebuffer that the output
    // will be rendered to. This is done through the
    // VkPipelineViewportStateCreateInfo
    VkViewport viewport = {0};
    viewport.x = 0.0F;
    viewport.y = 0.0F;
    viewport.width = (float)swapChainExtent.width;
    viewport.height = (float)swapChainExtent.height;
    viewport.minDepth = 0.0F;
    viewport.maxDepth = 1.0F;

    // scissor rectangle:
    // --------------------------
    // This is used to specify the region of the framebuffer that the output
    // will be rendered to. This is done through the
    // VkPipelineViewportStateCreateInfo
    VkRect2D scissor = {0};
    scissor.offset.x = 0;
    scissor.offset.y = 0;
    scissor.extent = swapChainExtent;

    VkPipelineViewportStateCreateInfo viewportState = {0};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    // 8. Rasterizer set up
    // --------------------------------
    // The next step is to set up the rasterizer. This is done through the
    // VkPipelineRasterizationStateCreateInfo structure.

    VkPipelineRasterizationStateCreateInfo rasterizer = {0};
    rasterizer.sType =
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    // The polygonMode determines how fragments are generated for geometry.
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0F;
    // The cullMode variable determines the type of face culling to use.
    rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
    rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;

    // The depthBiasEnable variable determines whether to add a constant value
    // to the depth of a fragment.
    rasterizer.depthBiasEnable = VK_FALSE;
    rasterizer.depthBiasConstantFactor = 0.0F;  // Optional
    rasterizer.depthBiasClamp = 0.0F;           // Optional
    rasterizer.depthBiasSlopeFactor = 0.0F;     // Optional

    // 9. Multisampling set up (Anti-aliasing)
    // --------------------------------
    // The next step is to set up multisampling. This is done through the
    // VkPipelineMultisampleStateCreateInfo structure.
    // Multisampling is one of the ways to perform anti-aliasing.
    // It works by combining the fragment shader results of multiple polygons
    // that rasterize to the same pixel.

    VkPipelineMultisampleStateCreateInfo multisampling = {0};
    multisampling.sType =
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    multisampling.minSampleShading = 1.0F;           // Optional
    multisampling.pSampleMask = NULL;                // Optional
    multisampling.alphaToCoverageEnable = VK_FALSE;  // Optional
    multisampling.alphaToOneEnable = VK_FALSE;       // Optional

    // 10. Color blending set up
    // --------------------------------
    // The next step is to set up color blending. This is done through the
    // VkPipelineColorBlendAttachmentState structure.
    // Color blending determines how the new color is combined with the old
    // color in the framebuffer.

    VkPipelineColorBlendAttachmentState colorBlendAttachment = {0};
    colorBlendAttachment.colorWriteMask =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
        VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = VK_FALSE;
    colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE;  // Optional
    colorBlendAttachment.dstColorBlendFactor =
        VK_BLEND_FACTOR_ZERO;                                        // Optional
    colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;             // Optional
    colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;  // Optional
    colorBlendAttachment.dstAlphaBlendFactor =
        VK_BLEND_FACTOR_ZERO;                             // Optional
    colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;  // Optional

    VkPipelineColorBlendStateCreateInfo colorBlending = {0};
    colorBlending.sType =
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.logicOp = VK_LOGIC_OP_COPY;  // Optional
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;
    colorBlending.blendConstants[0] = 0.0F;  // Optional
    colorBlending.blendConstants[1] = 0.0F;  // Optional
    colorBlending.blendConstants[2] = 0.0F;  // Optional
    colorBlending.blendConstants[3] = 0.0F;  // Optional

    // 11. Pipeline layout
    // --------------------------------
    // The next step is to set up the pipeline layout. This is done through the
    // VkPipelineLayoutCreateInfo structure.
    // A pipeline layout is a collection of resources that are used in a
    // pipeline.

    AP_LOG_DEBUG("vk: creating pipeline layout");

    VkPipelineLayoutCreateInfo pipelineLayoutInfo = {0};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 0;          // Optional
    pipelineLayoutInfo.pSetLayouts = NULL;          // Optional
    pipelineLayoutInfo.pushConstantRangeCount = 0;  // Optional
    pipelineLayoutInfo.pPushConstantRanges = NULL;  // Optional

    if (vkCreatePipelineLayout(device, &pipelineLayoutInfo, NULL,
                               &g_vk_pipeline_layout) != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_PIPELINE_LAYOUT_CREATE,
                      "vk: failed to create pipeline layout");
    }
    AP_LOG_DEBUG("vk: pipeline layout created");

    // 12. Create a render pass
    // --------------------------------
    // The next step is to create a render pass. This is done through the
    // VkRenderPassCreateInfo structure.
    // A render pass is a collection of attachments, subpasses, and dependencies
    // that describe how the rendering will be performed.
    err = ap_vk_pipeline_createRenderPass(device, &g_vk_pipeline_renderPass,
                                          swapChainImageFormat);
    if (err != AP_OK) {
        return err;
    }

    AP_LOG_DEBUG("vk: pipeline render pass created");

    // 13. Graphics pipeline creation
    // --------------------------------
    // The final step is to create the graphics pipeline. This is done through
    // the VkGraphicsPipelineCreateInfo structure.
    // A graphics pipeline is the sequence of operations that take the vertices
    // and textures of your meshes all the way to the pixels in the framebuffer.

    VkGraphicsPipelineCreateInfo pipelineInfo = {0};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;

    // We can now combine all of the structures and objects defined above into
    // the VkGraphicsPipelineCreateInfo structure.

    // Shader stages: the shader modules that define the functionality of the
    // programmable stages of the graphics pipeline
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;

    // Fixed-function state: all of the structures that define the
    // fixed-function stages of the pipeline, like input assembly, rasterizer,
    // viewport and color blending

    // Vertex input
    // --------------------------
    pipelineInfo.pVertexInputState = &vertexInputInfo;

    // Input assembly
    // --------------------------
    pipelineInfo.pInputAssemblyState = &inputAssembly;

    // Viewport and scissor
    // --------------------------
    pipelineInfo.pViewportState = &viewportState;

    // Rasterizer
    // --------------------------
    pipelineInfo.pRasterizationState = &rasterizer;

    // Multisampling
    // --------------------------
    pipelineInfo.pMultisampleState = &multisampling;

    // Color blending
    // --------------------------
    pipelineInfo.pColorBlendState = &colorBlending;

    // Dynamic state
    // --------------------------
    pipelineInfo.pDynamicState = &dynamicState;

    // Pipeline layout
    // --------------------------
    pipelineInfo.layout = g_vk_pipeline_layout;

    // Render pass
    // --------------------------
    pipelineInfo.renderPass = g_vk_pipeline_renderPass;
    pipelineInfo.subpass = 0;  // index of the subpass in the render pass

    // Base pipeline handle
    pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;  // Optional
    pipelineInfo.basePipelineIndex = -1;               // Optional

    // !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
    // Finally, we can create the graphics pipeline by calling
    // vkCreateGraphicsPipelines.
    // !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
    if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo,
                                  NULL, &g_vk_pipeline) != VK_SUCCESS) {
        AP_RETURN_ERR(AP_ERR_VK_PIPELINE_CREATE,
                      "vk: failed to create graphics pipeline");
    }

    AP_LOG_DEBUG("vk: graphics pipeline created successfully");

    return AP_OK;
}

// ---------------------------------------------------------
apError ap_vk_pipeline_createFramebuffers(
    apVkPipelineCreateFramebuffersParams* params) {
    // sanity checks
    AP_ASSERT(g_vk_pipeline_init);
    AP_ASSERT(g_vk_pipeline_allocator);
    AP_ASSERT(params->logicalDevice != VK_NULL_HANDLE);

    // allocate memory for the framebuffers
    apError err = ap_mem_malloc(
        g_vk_pipeline_allocator, (void**)&g_vk_pipeline_framebuffers,
        params->swapChainImageCount * sizeof(VkFramebuffer));
    if (err != AP_OK) {
        return err;
    }

    // set the number of framebuffers
    g_vk_pipeline_framebuffer_count = params->swapChainImageCount;

    // create the framebuffers
    // -----------------------
    // The framebuffers are created for each image view in the swap chain.
    // The framebuffers are used to render the images to the screen.
    for (size_t i = 0; i < params->swapChainImageCount; i++) {
        VkImageView attachments[] = {params->swapChainImageViews[i]};

        VkFramebufferCreateInfo framebufferInfo = {0};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = g_vk_pipeline_renderPass;
        framebufferInfo.attachmentCount = 1;
        framebufferInfo.pAttachments = attachments;
        framebufferInfo.width = (params->swapChainExtent).width;
        framebufferInfo.height = (params->swapChainExtent).height;
        framebufferInfo.layers = 1;

        if (vkCreateFramebuffer(params->logicalDevice, &framebufferInfo, NULL,
                                &g_vk_pipeline_framebuffers[i]) != VK_SUCCESS) {
            AP_RETURN_ERR(AP_ERR_VK_SWAPCHAIN_CREATE_FRAMEBUFFERS,
                          "vk: failed to create framebuffers");
        }
    }

    AP_LOG_DEBUG("vk: framebuffer(s) created successfully");

    return AP_OK;
}

// ---------------------------------------------------------
void ap_vk_pipeline_shutDown(VkDevice device) {
    // Shutdown Vulkan pipeline submodule
    AP_LOG_DEBUG("vk: shutting down Vulkan pipeline submodule");

    // Free framebuffers
    if (g_vk_pipeline_framebuffers) {
        for (apUInt32 i = 0; i < g_vk_pipeline_framebuffer_count; i++) {
            vkDestroyFramebuffer(device, g_vk_pipeline_framebuffers[i], NULL);
        }
        AP_MEM_FREE(g_vk_pipeline_allocator, g_vk_pipeline_framebuffers);
    }

    // Destroy the graphics pipeline
    if (g_vk_pipeline != VK_NULL_HANDLE) {
        vkDestroyPipeline(device, g_vk_pipeline, NULL);
    }

    // Destroy the pipeline layout
    if (g_vk_pipeline_layout != VK_NULL_HANDLE) {
        vkDestroyPipelineLayout(device, g_vk_pipeline_layout, NULL);
    }

    // Destroy the render pass
    if (g_vk_pipeline_renderPass != VK_NULL_HANDLE) {
        vkDestroyRenderPass(device, g_vk_pipeline_renderPass, NULL);
    }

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

// ---------------------------------------------------------
VkPipeline ap_vk_pipeline_getGraphicsPipeline(void) {
    AP_ASSERT(g_vk_pipeline_init);
    AP_ASSERT(g_vk_pipeline != VK_NULL_HANDLE);
    return g_vk_pipeline;
}

// ---------------------------------------------------------
VkRenderPass ap_vk_pipeline_getRenderPass(void) {
    AP_ASSERT(g_vk_pipeline_init);
    AP_ASSERT(g_vk_pipeline_renderPass != VK_NULL_HANDLE);
    return g_vk_pipeline_renderPass;
}

// ---------------------------------------------------------
VkFramebuffer* ap_vk_pipeline_getFramebuffers(void) {
    AP_ASSERT(g_vk_pipeline_init);
    AP_ASSERT(g_vk_pipeline_framebuffers);
    return g_vk_pipeline_framebuffers;
}
