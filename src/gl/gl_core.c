
/*
 * Santería - A game engine in C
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
 * gl_core.c
 * ---------------
 * Renderer (core functions)
 */

// clang-format off
#include "santeria/log.h"
#include "gl/gl_internal.h"
#include "gl/gl_mesh_internal.h"
#include "gl/vk/vk_core.h"
#include "gl/vk/vk_devices.h"
#include "gl/vk/vk_draw.h"
#include "gl/vk/vk_pipeline.h"
#include "gl/vk/vk_swapchain.h"
#include "gl/vk/vk_window_surface.h"
#include "santeria/gl/gl_core.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_gfx.h"
// clang-format on

static snPALGraphicsContext* g_gl_ctx = NULL;     // graphics context
static snMemoryAllocator* g_gl_allocator = NULL;  // memory allocator
static snBool g_gl_init = false;  // sn_gl_init completed successfully

// FIXME: temporary. The triangle ex_gl_triangle shows, as a built-in mesh.
// It goes away once sn_gl_frameBegin/sn_gl_draw/sn_gl_frameEnd let callers
// draw their own meshes.
static snGLMesh* g_gl_triangle = NULL;

/**
 * @brief Creates the built-in triangle mesh drawn by sn_gl_renderOneFrame.
 *
 * Positions are in clip space (no transforms yet). With Vulkan's Y-down clip
 * space the vertices wind clockwise on screen, matching the pipeline's front
 * face.
 *
 * @return SN_OK, or the error from sn_gl_meshNew.
 */
static snError sn_gl_createBuiltinTriangle(void) {
    static const snGLVertex vertices[] = {
        {{0.0F, -0.5F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
        {{0.5F, 0.5F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
        {{-0.5F, 0.5F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 1.0F}},
    };
    static const snUInt16 indices[] = {0, 1, 2};

    return sn_gl_meshNew(&g_gl_triangle, &(snGLMeshNewParams){
                                             .vertices = vertices,
                                             .vertexCount = 3,
                                             .indices = indices,
                                             .indexCount = 3,
                                         });
}

/**
 * @brief Initializes the graphics context for the application.
 *
 * This function sets up the graphics context by creating a new context with
 * specified options such as width, height, and title. It logs the
 * initialization process and handles any errors that occur during the creation
 * of the graphics context. Finally, it shows the created window.
 *
 * @return snError Returns SN_OK on success, or an appropriate error code on
 * failure.
 */
static snError sn_gl_initGraphicsContext(void) {
    // Initialize the graphics context
    SN_LOG_INFO("gl: initializing the graphics context");

    // FIXME: this must be done in a more flexible way
    snError err = sn_gfx_contextNew(&g_gl_ctx, &(snPALGraphicsContextNewParams){
                                                   .width = 800,
                                                   .height = 600,
                                                   .title = "Example Window",
                                                   .enable_gl = true,
                                               });
    if (err != SN_OK) {
        SN_RETURN_ERR(err, "gl: error creating a new graphics context: %s",
                      sn_err_getLastError());
    }

    // finally, show the window
    err = sn_gfx_contextShow(g_gl_ctx);
    if (err != SN_OK) {
        SN_RETURN_ERR(err, "gl: error showing the graphics context: %s",
                      sn_err_getLastError());
    }
    return SN_OK;
}

/**
 * @brief Destroys the current graphics context.
 */
static void sn_gl_destroyWindow(void) {
    if (g_gl_ctx) {
        sn_gfx_contextDestroy(g_gl_ctx);
    }
    g_gl_ctx = NULL;
}

// ---------------------------------------------------------
snError sn_gl_init(snGLInitParams* params) {
    SN_ASSERT(params != NULL);
    SN_ASSERT(params->allocator != NULL);
    SN_ASSERT(sn_pal_wasInit());

    snError err = SN_OK;

    // Initialize the renderer
    SN_LOG_INFO("gl: initializing the renderer");

    // Initialize the window
    err = sn_gl_initGraphicsContext();
    if (err != SN_OK) {
        return err;
    }

    // Store the allocator
    g_gl_allocator = params->allocator;

    // Initialize Vulkan
    // FIXME: at the moment we're just passing the same allocator
    // for every submodule, but we might need to change this later
    // especially since we can isolate memory leaks to a specific
    // submodule
    // FIXME: at the moment, there is a memory somewhere, and since
    // this code base is growing big and complex, we need to be able
    // to track memory leaks to a specific submodule, and besides,
    // I don't think it's a bad idea to have a memory allocator for
    // each submodule anyway
    err = sn_vk_init(&(snVkInitParams){
        .ext_allocator =
            g_gl_allocator,  // extension submodule memory allocator
        .dev_allocator = g_gl_allocator,  // device submodule memory allocator
        .swap_allocator =
            g_gl_allocator,   // swapchain submodule memory allocator
        .gfx_ctx = g_gl_ctx,  // graphics context from PAL
        .pipeline_allocator =
            g_gl_allocator,  // pipeline submodule memory allocator
        .shader_allocator =
            g_gl_allocator,  // shader submodule memory allocator
        .command_allocator =
            g_gl_allocator,  // command submodule memory allocator
    });
    if (err != SN_OK) {
        return err;
    }

    g_gl_init = true;

    // Built-in triangle (temporary, see g_gl_triangle)
    err = sn_gl_createBuiltinTriangle();
    if (err != SN_OK) {
        SN_RETURN_ERR(err, "gl: failed to create the built-in triangle: %s",
                      sn_err_getLastError());
    }

    return err;
}

// ---------------------------------------------------------
void sn_gl_shutDown(void) {
    // Shutdown Vulkan first: the window surface must be destroyed
    // before the native window it belongs to
    // Meshes must go while the device still exists
    sn_gl_meshDestroy(g_gl_triangle);
    g_gl_triangle = NULL;

    g_gl_init = false;
    sn_vk_shutDown();

    // Destroy the graphics context
    sn_gl_destroyWindow();

    // Reset the allocator
    g_gl_allocator = NULL;
}

// ---------------------------------------------------------
void sn_gl_renderOneFrame(void) {
    SN_ASSERT(g_gl_triangle != NULL);

    // Compile all parameters for drawing a frame
    snVkDrawFrameParams drawParams = {0};
    drawParams.device = sn_vk_dev_getLogicalDevice();
    drawParams.physicalDevice = sn_vk_dev_getPhysicalDevice();
    drawParams.graphicsQueue = sn_vk_dev_getGraphicsQueue();
    drawParams.presentQueue = sn_vk_dev_getPresentationQueue();
    drawParams.graphicsQueueFamilyIndex =
        sn_vk_dev_getGraphicsQueueFamilyIndex();
    drawParams.presentQueueFamilyIndex =
        sn_vk_dev_getPresentationQueueFamilyIndex();
    drawParams.graphicsPipeline = sn_vk_pipeline_getGraphicsPipeline();
    drawParams.renderPass = sn_vk_pipeline_getRenderPass();
    drawParams.swapchainExtent = sn_vk_swap_getExtent();
    drawParams.swapchainFramebuffers = sn_vk_swap_getFramebuffers();
    drawParams.swapchain = sn_vk_swap_getSwapChain();
    drawParams.surface = sn_vk_wsurf_getSurface();
    drawParams.ctx = g_gl_ctx;
    drawParams.vertexBuffer = g_gl_triangle->vertexBuffer;
    drawParams.indexBuffer = g_gl_triangle->indexBuffer;
    drawParams.indexCount = g_gl_triangle->indexCount;

    // actually draw the frame
    sn_vk_draw_renderOneFrame(&drawParams);
}

// ---------------------------------------------------------
snBool sn_gl_isInitialized(void) { return g_gl_init; }

// ---------------------------------------------------------
snMemoryAllocator* sn_gl_getAllocator(void) {
    return g_gl_init ? g_gl_allocator : NULL;
}
