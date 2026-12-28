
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
#include <math.h>
#include <stdint.h>

#include "santeria/log.h"
#include "gl/gl_internal.h"
#include "gl/gl_mesh_internal.h"
#include "gl/gl_queue.h"
#include "gl/vk/vk_core.h"
#include "gl/vk/vk_devices.h"
#include "gl/vk/vk_draw.h"
#include "gl/vk/vk_pipeline.h"
#include "gl/vk/vk_swapchain.h"
#include "gl/vk/vk_uniform.h"
#include "gl/vk/vk_window_surface.h"
#include "santeria/gl/gl_core.h"
#include "santeria/gl/gl_light.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/math/math_matrix.h"
#include "santeria/math/math_numbers.h"
#include "santeria/math/math_vector.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_gfx.h"
// clang-format on

static snPALGraphicsContext* g_gl_ctx = NULL;     // graphics context
static snMemoryAllocator* g_gl_allocator = NULL;  // memory allocator
static snBool g_gl_init = false;  // sn_gl_init completed successfully

static snBool g_gl_frameStarted = false;  // between frameBegin and frameEnd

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

    sn_gl_queue_init(g_gl_allocator);
    g_gl_init = true;

    return err;
}

// ---------------------------------------------------------
void sn_gl_shutDown(void) {
    // Nothing to do if sn_gl_init never got as far as creating the window
    if (g_gl_ctx == NULL) {
        return;
    }

    // Drop the queue before anything else: its meshes are destroyed by now, so
    // they must not be recorded
    sn_gl_queue_shutDown();

    // An open frame is closed first, so its command buffer is not left
    // recording when the device goes away
    if (g_gl_frameStarted) {
        SN_LOG_WARN("gl: shutting down with an open frame, ending it");
        (void)sn_gl_frameEnd();
    }

    // Shutdown Vulkan first: the window surface must be destroyed
    // before the native window it belongs to
    g_gl_init = false;
    sn_vk_shutDown();

    // Destroy the graphics context
    sn_gl_destroyWindow();

    // Reset the allocator
    g_gl_allocator = NULL;
}

/**
 * @brief Gathers the current handles every frame step needs.
 *
 * Read each time: the swapchain handles change when it is recreated.
 *
 * @param params The parameters to fill.
 */
static void sn_gl_gatherFrameParams(snVkDrawFrameParams* params) {
    params->device = sn_vk_dev_getLogicalDevice();
    params->physicalDevice = sn_vk_dev_getPhysicalDevice();
    params->graphicsQueue = sn_vk_dev_getGraphicsQueue();
    params->presentQueue = sn_vk_dev_getPresentationQueue();
    params->graphicsQueueFamilyIndex = sn_vk_dev_getGraphicsQueueFamilyIndex();
    params->presentQueueFamilyIndex =
        sn_vk_dev_getPresentationQueueFamilyIndex();
    params->graphicsPipeline = sn_vk_pipeline_getGraphicsPipeline();
    params->pipelineLayout = sn_vk_pipeline_getLayout();
    params->renderPass = sn_vk_pipeline_getRenderPass();
    params->swapchainExtent = sn_vk_swap_getExtent();
    params->swapchainFramebuffers = sn_vk_swap_getFramebuffers();
    params->swapchain = sn_vk_swap_getSwapChain();
    params->surface = sn_vk_wsurf_getSurface();
    params->ctx = g_gl_ctx;
}

// ---------------------------------------------------------
snError sn_gl_frameBegin(void) {
    if (!g_gl_init) {
        SN_RETURN_ERR(SN_ERR_GL_NOT_INITIALIZED,
                      "gl: sn_gl_frameBegin called before sn_gl_init");
    }
    if (g_gl_frameStarted) {
        SN_RETURN_ERR(SN_ERR_GL_FRAME_ALREADY_STARTED,
                      "gl: sn_gl_frameBegin called with a frame already open");
    }

    snVkDrawFrameParams params = {0};
    sn_gl_gatherFrameParams(&params);

    snError err = sn_vk_draw_frameBegin(&params);
    if (err != SN_OK) {
        // the caller skips this frame; the last error is already set. What was
        // queued for it is dropped
        sn_gl_queue_reset();
        return err;
    }

    g_gl_frameStarted = true;

    return SN_OK;
}

// ---------------------------------------------------------
snError sn_gl_setLight(const snGLLight* light) {
    if (!g_gl_init) {
        SN_RETURN_ERR(SN_ERR_GL_NOT_INITIALIZED,
                      "gl: sn_gl_setLight called before sn_gl_init");
    }
    if (light == NULL) {
        SN_RETURN_ERR(SN_ERR_GL_INVALID_ARGUMENT,
                      "gl: sn_gl_setLight needs a light");
    }
    if (light->type != SN_GL_LIGHT_SPOT) {
        SN_RETURN_ERR(SN_ERR_GL_INVALID_ARGUMENT,
                      "gl: sn_gl_setLight: unsupported light type %d",
                      (int)light->type);
    }
    snFloat32 dirLength =
        sqrtf(sn_math_vector3fDot(light->direction, light->direction));
    if (!(dirLength > 0.0F)) {
        SN_RETURN_ERR(SN_ERR_GL_INVALID_ARGUMENT,
                      "gl: sn_gl_setLight: direction has zero length");
    }
    if (!(light->range > 0.0F) || !(light->intensity >= 0.0F)) {
        SN_RETURN_ERR(SN_ERR_GL_INVALID_ARGUMENT,
                      "gl: sn_gl_setLight: range must be above 0 and "
                      "intensity must not be negative");
    }
    // The upper bound keeps cos(outerCone) above 0
    if (!(light->innerCone >= 0.0F) ||
        !(light->innerCone <= light->outerCone) ||
        !(light->outerCone < SN_MATH_PI / 2.0F)) {
        SN_RETURN_ERR(SN_ERR_GL_INVALID_ARGUMENT,
                      "gl: sn_gl_setLight: cone angles must satisfy "
                      "0 <= inner <= outer < pi/2");
    }

    snVector3f dir = sn_math_vector3fNormalize(light->direction);
    snVkLightUBO ubo = {0};
    ubo.position[0] = light->position.x;
    ubo.position[1] = light->position.y;
    ubo.position[2] = light->position.z;
    ubo.type = (snInt32)light->type;
    ubo.direction[0] = dir.x;
    ubo.direction[1] = dir.y;
    ubo.direction[2] = dir.z;
    ubo.range = light->range;
    ubo.color[0] = light->color.r;
    ubo.color[1] = light->color.g;
    ubo.color[2] = light->color.b;
    ubo.intensity = light->intensity;
    ubo.ambient[0] = light->ambient.r;
    ubo.ambient[1] = light->ambient.g;
    ubo.ambient[2] = light->ambient.b;
    ubo.cosInner = cosf(light->innerCone);
    ubo.cosOuter = cosf(light->outerCone);
    sn_gl_queue_setLight(&ubo);
    return SN_OK;
}

// ---------------------------------------------------------
snError sn_gl_setViewProjection(const snMat4f* viewProj) {
    if (!g_gl_init) {
        SN_RETURN_ERR(SN_ERR_GL_NOT_INITIALIZED,
                      "gl: sn_gl_setViewProjection called before sn_gl_init");
    }
    if (viewProj == NULL) {
        SN_RETURN_ERR(SN_ERR_GL_INVALID_ARGUMENT,
                      "gl: sn_gl_setViewProjection needs a matrix");
    }

    return sn_gl_queue_pushView(viewProj);
}

// ---------------------------------------------------------
snError sn_gl_draw(const snGLMesh* mesh, const snMat4f* model) {
    if (!g_gl_init) {
        SN_RETURN_ERR(SN_ERR_GL_NOT_INITIALIZED,
                      "gl: sn_gl_draw called before sn_gl_init");
    }
    if (mesh == NULL || model == NULL) {
        SN_RETURN_ERR(SN_ERR_GL_MESH_INVALID,
                      "gl: sn_gl_draw needs a mesh and a model matrix");
    }

    return sn_gl_queue_pushDraw(mesh, model);
}

// Records the queued light and draws into the open frame, in call order
static void sn_gl_recordQueue(void) {
    const snGLQueue* queue = sn_gl_queue_get();
    VkPipelineLayout layout = sn_vk_pipeline_getLayout();

    // The slot's UBO still holds the light of the frame that used it before,
    // so it is written every frame
    sn_vk_uniform_writeLight(sn_vk_draw_getCurrentFrame(), &queue->light);

    // Camera of draws queued before any sn_gl_setViewProjection. It sees the
    // box from (-1, -1, -1) to (1, 1, 1) with +X right, +Y up and +Z towards
    // the viewer, the same axes as a camera built with sn_math_mat4fLookAt.
    snMat4f defaultViewProj;
    sn_math_mat4fOrthographic(&defaultViewProj, -1.0F, 1.0F, -1.0F, 1.0F, -1.0F,
                              1.0F);

    // Push constants do not carry over between command buffers: the first
    // draw always pushes its view
    snUInt32 pushedView = UINT32_MAX;
    for (snUInt32 i = 0; i < queue->drawCount; i++) {
        const snGLQueuedDraw* draw = &queue->draws[i];
        if (draw->view != pushedView) {
            pushedView = draw->view;
            const snMat4f* viewProj = pushedView == 0
                                          ? &defaultViewProj
                                          : &queue->views[pushedView - 1];
            sn_vk_draw_pushConstants(layout, SN_VK_PUSH_VIEWPROJ_OFFSET,
                                     sizeof(*viewProj), viewProj);
        }
        sn_vk_draw_recordDraw(&(snVkDrawCallParams){
            .layout = layout,
            .vertexBuffer = draw->mesh->vertexBuffer,
            .indexBuffer = draw->mesh->indexBuffer,
            .indexCount = draw->mesh->indexCount,
            .pushData = &draw->model,
            .pushSize = sizeof(draw->model),
        });
    }
}

// ---------------------------------------------------------
snError sn_gl_frameEnd(void) {
    if (!g_gl_frameStarted) {
        SN_RETURN_ERR(SN_ERR_GL_FRAME_NOT_STARTED,
                      "gl: sn_gl_frameEnd called without sn_gl_frameBegin");
    }

    sn_gl_recordQueue();
    sn_gl_queue_reset();

    // The frame is closed even if ending it fails
    g_gl_frameStarted = false;

    snVkDrawFrameParams params = {0};
    sn_gl_gatherFrameParams(&params);
    return sn_vk_draw_frameEnd(&params);
}

// ---------------------------------------------------------
snError sn_gl_renderOneFrame(void) {
    snError err = sn_gl_frameBegin();
    if (err == SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED ||
        err == SN_ERR_VK_DRAW_WINDOW_MINIMIZED) {
        return SN_OK;  // nothing to draw on this time, not a failure
    }
    if (err != SN_OK) {
        return err;
    }
    return sn_gl_frameEnd();
}

// ---------------------------------------------------------
snBool sn_gl_isInitialized(void) { return g_gl_init; }

// ---------------------------------------------------------
snMemoryAllocator* sn_gl_getAllocator(void) {
    return g_gl_init ? g_gl_allocator : NULL;
}
