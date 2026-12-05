/*
 * ex_window.c
 * ---------------
 * Example of creating a graphics context using the PAL.
 */

#include <stdio.h>

#include "santeria/error.h"
#include "santeria/gl/gl_core.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/math/math_matrix.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"

#define GCTX_WIDTH 800  // window width
#define GCTX_HEIGHT 600
#define GCTX_TITLE "Example Window"  // window title

static snMemoryAllocator* allocator = NULL;
static snGLMesh* triangle = NULL;

// The triangle, with +X right, +Y up and +Z towards the viewer. The model
// matrix is the identity and there is no camera, so GL's default view shows
// the box from -1 to 1 on every axis, stretched to the window. The indices
// go top, bottom-left, bottom-right: counter-clockwise as seen from +Z, the
// pipeline's front face.
static const snGLVertex k_vertices[] = {
    // position, color, normal
    {{0.0F, 0.5F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
    {{0.5F, -0.5F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
    {{-0.5F, -0.5F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 1.0F}},
};
static const snUInt16 k_indices[] = {0, 2, 1};

// ---------------------------------------------------------
static void shutDown(snError err) {
    // Destroy the mesh while the renderer is still up
    sn_gl_meshDestroy(triangle);
    triangle = NULL;

    // Destroy the renderer
    sn_gl_shutDown();

    // Shutdown the platform abstraction layer.
    sn_pal_shutDown();

    // Destroy the memory allocator.
    if (allocator != NULL) {
        sn_mem_allocatorDestroy(allocator);
    }

    // Print the error message.
    if (err != SN_OK) {
        printf("Error: %s\n", sn_err_getLastError());
    }
}

// ---------------------------------------------------------
int main(void) {
    snError err;  // err
    snPALEvent event;

    // Initialize the memory allocator.
    err = sn_mem_allocatorNew(&allocator, SN_MALLOC_TYPE_STDC);
    if (err != SN_OK) {
        return -1;
    }

    // Initialize the platform abstraction layer.
    err = sn_pal_init(&(snPALInitParams){
        .core_allocator = allocator,
        .gfx_allocator = allocator,
    });
    if (err != SN_OK) {
        shutDown(err);
        return -1;
    }

    // Initialize the renderer
    err = sn_gl_init(&(snGLInitParams){.allocator = allocator});
    if (err != SN_OK) {
        shutDown(err);
        return -1;
    }

    // Upload the triangle to the GPU
    err = sn_gl_meshNew(&triangle, &(snGLMeshNewParams){
                                       .vertices = k_vertices,
                                       .vertexCount = 3,
                                       .indices = k_indices,
                                       .indexCount = 3,
                                   });
    if (err != SN_OK) {
        shutDown(err);
        return -1;
    }

    // No transform: the triangle is drawn where its vertices are
    snMat4f model;
    sn_math_mat4fIdentity(&model);

    // Poll events (this is mostly for input).
    while (true) {
        sn_pal_pollEvents(&event);
        if (event == SN_PAL_EVT_QUIT) {
            break;
        }

        // Render a frame. When sn_gl_frameBegin fails (window minimized,
        // swap chain just recreated after a resize) the frame is skipped.
        if (sn_gl_frameBegin() == SN_OK) {
            sn_gl_draw(triangle, &model);
            sn_gl_frameEnd();
        }
    }

    // Shutdown the platform abstraction layer.
    shutDown(err);

    // Return success.
    return 0;
}
