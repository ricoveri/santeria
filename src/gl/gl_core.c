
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
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_gfx.h"
#include "santeria/gl/gl_core.h"
#include "gl/vk/vk_core.h"
#include "gl/vk/vk_devices.h"
#include "gl/vk/vk_draw.h"
#include "gl/vk/vk_pipeline.h"
#include "gl/vk/vk_swapchain.h"
#include "gl/vk/vk_window_surface.h"
// clang-format on

static snPALGraphicsContext* g_gl_ctx = NULL;     // graphics context
static snMemoryAllocator* g_gl_allocator = NULL;  // memory allocator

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
static snError ap_gl_initGraphicsContext(void) {
    // Initialize the graphics context
    SN_LOG_INFO("gl: initializing the graphics context");

    // FIXME: this must be done in a more flexible way
    snError err = sn_gfx_contextNew(&g_gl_ctx, &(snPALGraphicsContextNewParams){
                                                   .width = 800,
                                                   .height = 600,
                                                   .title = "Example Window",
                                               });
    if (err != SN_OK) {
        SN_RETURN_ERR(err, "gl: error creating a new graphics context: %s",
                      sn_err_getLastError());
    }

    // finally, show the window
    sn_gfx_contextShow(g_gl_ctx);
    return SN_OK;
}

/**
 * @brief Destroys the current graphics context.
 */
static void ap_gl_destroyWindow(void) {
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
    err = ap_gl_initGraphicsContext();
    if (err != SN_OK) {
        return err;
    }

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
    err = ap_vk_init(&(snVkInitParams){
        .core_allocator = params->allocator,  // core memory module allocator
        .wsurf_allocator =
            params->allocator,  // window surface submodule memory allocator
        .layer_allocator =
            params->allocator,  // layer submodule memory allocator
        .ext_allocator =
            params->allocator,  // extension submodule memory allocator
        .dev_allocator =
            params->allocator,  // device submodule memory allocator
        .swap_allocator =
            params->allocator,  // swapchain submodule memory allocator
        .gfx_ctx = g_gl_ctx,    // graphics context from PAL
        .pipeline_allocator =
            params->allocator,  // pipeline submodule memory allocator
        .shader_allocator =
            params->allocator,  // shader submodule memory allocator
        .command_allocator =
            params->allocator,  // command submodule memory allocator
    });
    if (err != SN_OK) {
        return err;
    }

    // Store the allocator
    g_gl_allocator = params->allocator;

    return err;
}

// ---------------------------------------------------------
void sn_gl_shutDown(void) {
    // Destroy the graphics context
    ap_gl_destroyWindow();

    // Shutdown Vulkan
    ap_vk_shutDown();

    // Reset the allocator
    g_gl_allocator = NULL;
}

// ---------------------------------------------------------
void sn_gl_renderOneFrame(void) {
    // Compile all parameters for drawing a frame
    apVkDrawFrameParams drawParams = {0};
    drawParams.device = ap_vk_dev_getLogicalDevice();
    drawParams.physicalDevice = ap_vk_dev_getPhysicalDevice();
    drawParams.graphicsQueue = ap_vk_dev_getGraphicsQueue();
    drawParams.presentQueue = ap_vk_dev_getPresentationQueue();
    drawParams.graphicsQueueFamilyIndex =
        ap_vk_dev_getGraphicsQueueFamilyIndex();
    drawParams.presentQueueFamilyIndex =
        ap_vk_dev_getPresentationQueueFamilyIndex();
    drawParams.graphicsPipeline = ap_vk_pipeline_getGraphicsPipeline();
    drawParams.renderPass = ap_vk_pipeline_getRenderPass();
    drawParams.swapchainExtent = ap_vk_swap_getExtent();
    drawParams.swapchainFramebuffers = ap_vk_swap_getFramebuffers();
    drawParams.swapchain = ap_vk_swap_getSwapChain();
    drawParams.surface = ap_vk_wsurf_getSurface();
    drawParams.ctx = g_gl_ctx;

    // actually draw the frame
    ap_vk_draw_renderOneFrame(&drawParams);
}
