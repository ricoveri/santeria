/*
 * ex_gl_cube_rotation.c
 * ---------------
 * ex_gl_cube, animated: the tilted, per-face colored cube spins clockwise
 * about its own vertical axis at 3 degrees per second, driven by elapsed time
 * (sn_time_getTicksNS).
 */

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

// Spin speed in degrees per second. Negative: clockwise as seen from above
// the cube (a positive angle about Y turns counter-clockwise).
#define SPIN_DEGREES_PER_SECOND (-6.0F)
#define NS_PER_SECOND 1e9

enum {
    FACE_COUNT = 6,
    VERTICES_PER_FACE = 4,
    INDICES_PER_FACE = 6,
    VERTEX_COUNT = FACE_COUNT * VERTICES_PER_FACE,  // 24
    INDEX_COUNT = FACE_COUNT * INDICES_PER_FACE,    // 36
};

// One face of the cube: its outward normal, its color and its 4 corners,
// listed counter-clockwise as seen from outside the cube (the winding
// convention, see snGLMeshNewParams)
typedef struct {
    snVector3f normal;
    snColor3f color;
    snVector3f corners[VERTICES_PER_FACE];
} cubeFace;

// A unit cube centered on the origin. Opposite faces get complementary
// colors, so no two adjacent faces share one: without shading, color is the
// only thing that tells the faces apart.
static const cubeFace k_faces[FACE_COUNT] = {
    // +X: red
    {{1.0F, 0.0F, 0.0F},
     {1.0F, 0.0F, 0.0F},
     {{0.5F, -0.5F, 0.5F},
      {0.5F, -0.5F, -0.5F},
      {0.5F, 0.5F, -0.5F},
      {0.5F, 0.5F, 0.5F}}},
    // -X: cyan
    {{-1.0F, 0.0F, 0.0F},
     {0.0F, 1.0F, 1.0F},
     {{-0.5F, -0.5F, -0.5F},
      {-0.5F, -0.5F, 0.5F},
      {-0.5F, 0.5F, 0.5F},
      {-0.5F, 0.5F, -0.5F}}},
    // +Y: green
    {{0.0F, 1.0F, 0.0F},
     {0.0F, 1.0F, 0.0F},
     {{-0.5F, 0.5F, 0.5F},
      {0.5F, 0.5F, 0.5F},
      {0.5F, 0.5F, -0.5F},
      {-0.5F, 0.5F, -0.5F}}},
    // -Y: magenta
    {{0.0F, -1.0F, 0.0F},
     {1.0F, 0.0F, 1.0F},
     {{-0.5F, -0.5F, -0.5F},
      {0.5F, -0.5F, -0.5F},
      {0.5F, -0.5F, 0.5F},
      {-0.5F, -0.5F, 0.5F}}},
    // +Z: blue
    {{0.0F, 0.0F, 1.0F},
     {0.0F, 0.0F, 1.0F},
     {{-0.5F, -0.5F, 0.5F},
      {0.5F, -0.5F, 0.5F},
      {0.5F, 0.5F, 0.5F},
      {-0.5F, 0.5F, 0.5F}}},
    // -Z: yellow
    {{0.0F, 0.0F, -1.0F},
     {1.0F, 1.0F, 0.0F},
     {{0.5F, -0.5F, -0.5F},
      {-0.5F, -0.5F, -0.5F},
      {-0.5F, 0.5F, -0.5F},
      {0.5F, 0.5F, -0.5F}}},
};

static snMemoryAllocator* allocator = NULL;
static snGLMesh* cube = NULL;

// ---------------------------------------------------------
// Expands the face table into 24 vertices (4 per face, so each face keeps its
// own normal and color) and 36 indices (2 triangles per face, both keeping
// the corners' counter-clockwise order)
static snError createCube(void) {
    snGLVertex vertices[VERTEX_COUNT];
    snUInt16 indices[INDEX_COUNT];

    for (int face = 0; face < FACE_COUNT; face++) {
        snUInt16 base = (snUInt16)(face * VERTICES_PER_FACE);
        for (int corner = 0; corner < VERTICES_PER_FACE; corner++) {
            vertices[base + corner] = (snGLVertex){
                .position = k_faces[face].corners[corner],
                .color = k_faces[face].color,
                .normal = k_faces[face].normal,
            };
        }

        // Triangles (0, 1, 2) and (2, 3, 0) of the face
        snUInt16* tri = &indices[face * INDICES_PER_FACE];
        tri[0] = base;
        tri[1] = base + 1;
        tri[2] = base + 2;
        tri[3] = base + 2;
        tri[4] = base + 3;
        tri[5] = base;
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

    // Model: model = Rx(35) * Ry(45 + spin). At start, Ry(45) turns +Z
    // towards +X and +X towards -Z, so +Z (blue) and -X (cyan) face the
    // camera; Rx then tips +Y (green) towards it. A cube seen head-on would
    // look like a flat square. The spin goes into Ry, before the tilt, so the
    // cube turns about its own vertical axis and its top stays in view.
    snMat4f rotY;
    snMat4f rotX;
    snMat4f model;
    sn_math_mat4fRotateX(&rotX, sn_math_degToRad(35.0F));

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

    // Elapsed time drives the spin, so its speed does not depend on the
    // frame rate
    snUInt64 startNS = sn_time_getTicksNS();

    // Poll events (this is mostly for input).
    while (true) {
        sn_pal_pollEvents(&event);
        if (event == SN_PAL_EVT_QUIT) {
            break;
        }

        // Rebuild the model matrix for the current angle
        snFloat32 seconds =
            (snFloat32)((double)(sn_time_getTicksNS() - startNS) /
                        NS_PER_SECOND);
        snFloat32 spinDegrees = SPIN_DEGREES_PER_SECOND * seconds;
        sn_math_mat4fRotateY(&rotY, sn_math_degToRad(45.0F + spinDegrees));
        sn_math_mat4fMultiply(&model, &rotX, &rotY);

        // Render a frame. When sn_gl_frameBegin fails (window minimized,
        // swap chain just recreated after a resize) the frame is skipped.
        // There is no depth buffer: back-face culling alone draws a single
        // convex cube correctly.
        if (sn_gl_frameBegin() == SN_OK) {
            sn_gl_setViewProjection(&viewProj);
            sn_gl_draw(cube, &model);
            sn_gl_frameEnd();
        }
    }

    shutDown(SN_OK);
    return 0;
}
