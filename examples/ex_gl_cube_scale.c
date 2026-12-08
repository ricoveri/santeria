/*
 * ex_gl_cube_scale.c
 * ---------------
 * ex_gl_cube, animated: the tilted, per-triangle colored cube grows from 1x to
 * 2x its size and back, the scale factor following a sine wave driven by
 * elapsed time (sn_time_getTicksNS).
 */

#include <math.h>
#include <stdio.h>

#include "santeria/error.h"
#include "santeria/gl/gl_core.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/math/math_color.h"
#include "santeria/math/math_matrix.h"
#include "santeria/math/math_numbers.h"
#include "santeria/math/math_vector.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_time.h"
#include "santeria/types.h"

// FIXME: the window size is fixed in gl_core.c. Once the viewport size can
// be queried, the projection's aspect ratio should follow it.
#define WINDOW_WIDTH 800.0F
#define WINDOW_HEIGHT 600.0F

// The scale factor oscillates between SCALE_MIN and SCALE_MAX, one full
// cycle (1x -> 2x -> 1x) every SCALE_PERIOD_SECONDS.
#define SCALE_MIN 1.0F
#define SCALE_MAX 2.0F
#define SCALE_PERIOD_SECONDS 4.0F
#define NS_PER_SECOND 1e9

enum {
    FACE_COUNT = 6,
    VERTICES_PER_FACE = 4,
    TRIANGLES_PER_FACE = 2,
    TRIANGLE_COUNT = FACE_COUNT * TRIANGLES_PER_FACE,  // 12
    VERTEX_COUNT = TRIANGLE_COUNT * 3,                 // 36
    INDEX_COUNT = VERTEX_COUNT,                        // 36
};

// One face of the cube: its outward normal and its 4 corners,
// listed counter-clockwise as seen from outside the cube (the winding
// convention, see snGLMeshNewParams)
typedef struct {
    snVector3f normal;
    snVector3f corners[VERTICES_PER_FACE];
} cubeFace;

// A unit cube centered on the origin.
static const cubeFace k_faces[FACE_COUNT] = {
    // +X
    {{1.0F, 0.0F, 0.0F},
     {{0.5F, -0.5F, 0.5F},
      {0.5F, -0.5F, -0.5F},
      {0.5F, 0.5F, -0.5F},
      {0.5F, 0.5F, 0.5F}}},
    // -X
    {{-1.0F, 0.0F, 0.0F},
     {{-0.5F, -0.5F, -0.5F},
      {-0.5F, -0.5F, 0.5F},
      {-0.5F, 0.5F, 0.5F},
      {-0.5F, 0.5F, -0.5F}}},
    // +Y
    {{0.0F, 1.0F, 0.0F},
     {{-0.5F, 0.5F, 0.5F},
      {0.5F, 0.5F, 0.5F},
      {0.5F, 0.5F, -0.5F},
      {-0.5F, 0.5F, -0.5F}}},
    // -Y
    {{0.0F, -1.0F, 0.0F},
     {{-0.5F, -0.5F, -0.5F},
      {0.5F, -0.5F, -0.5F},
      {0.5F, -0.5F, 0.5F},
      {-0.5F, -0.5F, 0.5F}}},
    // +Z
    {{0.0F, 0.0F, 1.0F},
     {{-0.5F, -0.5F, 0.5F},
      {0.5F, -0.5F, 0.5F},
      {0.5F, 0.5F, 0.5F},
      {-0.5F, 0.5F, 0.5F}}},
    // -Z
    {{0.0F, 0.0F, -1.0F},
     {{0.5F, -0.5F, -0.5F},
      {-0.5F, -0.5F, -0.5F},
      {-0.5F, 0.5F, -0.5F},
      {0.5F, 0.5F, -0.5F}}},
};

// One color per triangle, in the order createCube emits them (2 per face)
static const snColor3f k_triangleColors[TRIANGLE_COUNT] = {
    {1.0F, 0.0F, 0.0F}, {1.0F, 0.5F, 0.0F}, {1.0F, 1.0F, 0.0F},
    {0.5F, 1.0F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 1.0F, 0.5F},
    {0.0F, 1.0F, 1.0F}, {0.0F, 0.5F, 1.0F}, {0.0F, 0.0F, 1.0F},
    {0.5F, 0.0F, 1.0F}, {1.0F, 0.0F, 1.0F}, {1.0F, 0.0F, 0.5F},
};

static snMemoryAllocator* allocator = NULL;
static snGLMesh* cube = NULL;

// ---------------------------------------------------------
// Expands the face table into 12 triangles of 3 vertices each. Vertices are
// not shared between triangles, so each triangle carries its own color; the
// face's two triangles are (0, 1, 2) and (2, 3, 0), both keeping the corners'
// counter-clockwise order. The indices are then just 0, 1, 2, ...
static snError createCube(void) {
    static const int k_cornerOrder[TRIANGLES_PER_FACE][3] = {{0, 1, 2},
                                                             {2, 3, 0}};
    snGLVertex vertices[VERTEX_COUNT];
    snUInt16 indices[INDEX_COUNT];

    for (int face = 0; face < FACE_COUNT; face++) {
        for (int t = 0; t < TRIANGLES_PER_FACE; t++) {
            int triangle = face * TRIANGLES_PER_FACE + t;
            for (int v = 0; v < 3; v++) {
                int i = triangle * 3 + v;
                vertices[i] = (snGLVertex){
                    .position = k_faces[face].corners[k_cornerOrder[t][v]],
                    .color = k_triangleColors[triangle],
                    .normal = k_faces[face].normal,
                };
                indices[i] = (snUInt16)i;
            }
        }
    }

    return sn_gl_meshNew(&cube, &(snGLMeshNewParams){
                                    .vertices = vertices,
                                    .vertexCount = VERTEX_COUNT,
                                    .indices = indices,
                                    .indexCount = INDEX_COUNT,
                                });
}

// ---------------------------------------------------------
static void shutDown(snError err) {
    // Destroy the mesh while the renderer is still up
    sn_gl_meshDestroy(cube);
    cube = NULL;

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
    snError err;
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

    // Upload the cube to the GPU
    err = createCube();
    if (err != SN_OK) {
        shutDown(err);
        return -1;
    }

    // Model: model = Rx(35) * Ry(45) * S(scale). The fixed rotation is the
    // same as in ex_gl_cube: +Z (blue) and -X (cyan) face the camera, and Rx
    // tips +Y (green) towards it. The scale goes first (rightmost), so the
    // cube grows about its own center before being turned and tilted.
    snMat4f rotY;
    snMat4f rotX;
    snMat4f rot;
    snMat4f scale;
    snMat4f model;
    sn_math_mat4fRotateX(&rotX, sn_math_degToRad(35.0F));
    sn_math_mat4fRotateY(&rotY, sn_math_degToRad(45.0F));
    sn_math_mat4fMultiply(&rot, &rotX, &rotY);

    // Camera: 3 units in front of the cube, looking at its center, through a
    // 60 degree lens. Nothing moves, so the matrix is built once.
    snMat4f view;
    snMat4f proj;
    snMat4f viewProj;
    sn_math_mat4fLookAt(&view, (snVector3f){0.0F, 0.0F, 3.0F},
                        (snVector3f){0.0F, 0.0F, 0.0F},
                        (snVector3f){0.0F, 1.0F, 0.0F});
    sn_math_mat4fPerspective(&proj, sn_math_degToRad(60.0F),
                             WINDOW_WIDTH / WINDOW_HEIGHT, 0.1F, 100.0F);
    sn_math_mat4fViewProjection(&viewProj, &view, &proj);

    // Elapsed time drives the scale, so its speed does not depend on the
    // frame rate
    snUInt64 startNS = sn_time_getTicksNS();

    // Poll events (this is mostly for input).
    while (true) {
        sn_pal_pollEvents(&event);
        if (event == SN_PAL_EVT_QUIT) {
            break;
        }

        // Rebuild the model matrix for the current scale. The factor is
        // the midpoint of [SCALE_MIN, SCALE_MAX] shifted by a cosine of
        // amplitude half the range: it starts at SCALE_MIN at t = 0, reaches
        // SCALE_MAX at half a period and comes back.
        snFloat32 seconds =
            (snFloat32)((double)(sn_time_getTicksNS() - startNS) /
                        NS_PER_SECOND);
        snFloat32 phase = 2.0F * SN_MATH_PI * seconds / SCALE_PERIOD_SECONDS;
        snFloat32 factor = ((SCALE_MIN + SCALE_MAX) / 2.0F) -
                           (((SCALE_MAX - SCALE_MIN) / 2.0F) * cosf(phase));
        SN_MATH_MAT4_SCALE_UNIFORM(&scale, factor);
        sn_math_mat4fMultiply(&model, &rot, &scale);

        // Render a frame. When sn_gl_frameBegin fails (window minimized,
        // swap chain just recreated after a resize) the frame is skipped.
        if (sn_gl_frameBegin() == SN_OK) {
            sn_gl_setViewProjection(&viewProj);
            sn_gl_draw(cube, &model);
            sn_gl_frameEnd();
        }
    }

    shutDown(SN_OK);
    return 0;
}
