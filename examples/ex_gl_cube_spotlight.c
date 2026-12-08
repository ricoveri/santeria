/*
 * ex_gl_cube_spotlight.c
 * ---------------
 * A spot light orbits above a cube standing on a floor. Shows
 * sn_gl_setLight: the cone on the floor with a soft edge between the inner
 * and outer angles, diffuse shading on the cube faces, and a stretched
 * (non-uniform scale) cube whose normals stay correct.
 */

#include <math.h>
#include <stdio.h>

#include "santeria/error.h"
#include "santeria/gl/gl_core.h"
#include "santeria/gl/gl_light.h"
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

// The light circles the scene once every ORBIT_PERIOD_SECONDS, always
// pointing at the origin
#define ORBIT_RADIUS 2.0F
#define LIGHT_HEIGHT 4.0F
#define ORBIT_PERIOD_SECONDS 8.0F
#define NS_PER_SECOND 1e9

// The floor is a square of side 2 * FLOOR_HALF at height FLOOR_Y
#define FLOOR_HALF 6.0F
#define FLOOR_Y (-0.5F)

enum {
    FACE_COUNT = 6,
    VERTICES_PER_FACE = 4,
    CUBE_VERTEX_COUNT = FACE_COUNT * VERTICES_PER_FACE,  // 24
    CUBE_INDEX_COUNT = FACE_COUNT * 6,                   // 36
    FLOOR_VERTEX_COUNT = 4,
    FLOOR_INDEX_COUNT = 6,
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

static snMemoryAllocator* allocator = NULL;
static snGLMesh* cube = NULL;
static snGLMesh* floorMesh = NULL;

// ---------------------------------------------------------
// One shared vertex per corner and face: 4 per face, since each face needs its
// own normal. The face's two triangles are (0, 1, 2) and (0, 2, 3), both
// keeping the corners' counter-clockwise order.
static snError createCube(void) {
    snGLVertex vertices[CUBE_VERTEX_COUNT];
    snUInt16 indices[CUBE_INDEX_COUNT];
    const snColor3f white = {0.9F, 0.9F, 0.9F};

    for (int face = 0; face < FACE_COUNT; face++) {
        for (int v = 0; v < VERTICES_PER_FACE; v++) {
            vertices[(face * VERTICES_PER_FACE) + v] = (snGLVertex){
                .position = k_faces[face].corners[v],
                .color = white,
                .normal = k_faces[face].normal,
            };
        }
        snUInt16 base = (snUInt16)(face * VERTICES_PER_FACE);
        snUInt16* out = &indices[face * 6];
        out[0] = base;
        out[1] = (snUInt16)(base + 1);
        out[2] = (snUInt16)(base + 2);
        out[3] = base;
        out[4] = (snUInt16)(base + 2);
        out[5] = (snUInt16)(base + 3);
    }

    return sn_gl_meshNew(&cube, &(snGLMeshNewParams){
                                    .vertices = vertices,
                                    .vertexCount = CUBE_VERTEX_COUNT,
                                    .indices = indices,
                                    .indexCount = CUBE_INDEX_COUNT,
                                });
}

// ---------------------------------------------------------
// A big square facing +Y. Its corners go counter-clockwise as seen from above.
static snError createFloor(void) {
    const snColor3f gray = {0.6F, 0.6F, 0.6F};
    const snVector3f up = {0.0F, 1.0F, 0.0F};
    snGLVertex vertices[FLOOR_VERTEX_COUNT] = {
        {{-FLOOR_HALF, FLOOR_Y, FLOOR_HALF}, gray, up},
        {{FLOOR_HALF, FLOOR_Y, FLOOR_HALF}, gray, up},
        {{FLOOR_HALF, FLOOR_Y, -FLOOR_HALF}, gray, up},
        {{-FLOOR_HALF, FLOOR_Y, -FLOOR_HALF}, gray, up},
    };
    snUInt16 indices[FLOOR_INDEX_COUNT] = {0, 1, 2, 0, 2, 3};

    return sn_gl_meshNew(&floorMesh, &(snGLMeshNewParams){
                                         .vertices = vertices,
                                         .vertexCount = FLOOR_VERTEX_COUNT,
                                         .indices = indices,
                                         .indexCount = FLOOR_INDEX_COUNT,
                                     });
}

// ---------------------------------------------------------
static void shutDown(snError err) {
    // Destroy the meshes while the renderer is still up
    sn_gl_meshDestroy(cube);
    cube = NULL;
    sn_gl_meshDestroy(floorMesh);
    floorMesh = NULL;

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

    // Upload the meshes to the GPU
    err = createCube();
    if (err == SN_OK) {
        err = createFloor();
    }
    if (err != SN_OK) {
        shutDown(err);
        return -1;
    }

    // Cube model: stretched 1.5x along Y (non-uniform scale, so the normals
    // need the inverse transpose, which the vertex shader applies), then
    // turned 30 degrees about Y. Nothing moves, so it is built once.
    snMat4f scale;
    snMat4f rotY;
    snMat4f cubeModel;
    sn_math_mat4Scale(&scale, (snVector3f){1.0F, 1.5F, 1.0F});
    sn_math_mat4fRotateY(&rotY, sn_math_degToRad(30.0F));
    sn_math_mat4fMultiply(&cubeModel, &rotY, &scale);

    // Floor model: the mesh already sits at FLOOR_Y
    snMat4f floorModel;
    sn_math_mat4fIdentity(&floorModel);

    // Camera: above and in front, looking at the origin
    snMat4f view;
    snMat4f proj;
    snMat4f viewProj;
    sn_math_mat4fLookAt(&view, (snVector3f){0.0F, 4.0F, 7.0F},
                        (snVector3f){0.0F, 0.0F, 0.0F},
                        (snVector3f){0.0F, 1.0F, 0.0F});
    sn_math_mat4fPerspective(&proj, sn_math_degToRad(60.0F),
                             WINDOW_WIDTH / WINDOW_HEIGHT, 0.1F, 100.0F);
    sn_math_mat4fViewProjection(&viewProj, &view, &proj);

    // Elapsed time drives the orbit, so its speed does not depend on the
    // frame rate
    snUInt64 startNS = sn_time_getTicksNS();

    // Poll events (this is mostly for input).
    while (true) {
        sn_pal_pollEvents(&event);
        if (event == SN_PAL_EVT_QUIT) {
            break;
        }

        // The light circles above the scene and always looks at the origin
        snFloat32 seconds =
            (snFloat32)((double)(sn_time_getTicksNS() - startNS) /
                        NS_PER_SECOND);
        snFloat32 angle = 2.0F * SN_MATH_PI * seconds / ORBIT_PERIOD_SECONDS;
        snVector3f lightPos = {ORBIT_RADIUS * cosf(angle), LIGHT_HEIGHT,
                               ORBIT_RADIUS * sinf(angle)};
        snGLLight light = {
            .type = SN_GL_LIGHT_SPOT,
            .position = lightPos,
            .direction = {-lightPos.x, -lightPos.y, -lightPos.z},
            .color = {1.0F, 0.95F, 0.8F},
            .intensity = 2.0F,
            .range = 12.0F,
            .innerCone = sn_math_degToRad(15.0F),
            .outerCone = sn_math_degToRad(28.0F),
            .ambient = {0.05F, 0.05F, 0.08F},
        };

        // Render a frame. When sn_gl_frameBegin fails (window minimized,
        // swap chain just recreated after a resize) the frame is skipped.
        if (sn_gl_frameBegin() == SN_OK) {
            sn_gl_setViewProjection(&viewProj);
            // Once per frame, before the draws: the last call applies to the
            // whole frame
            sn_gl_setLight(&light);
            sn_gl_draw(floorMesh, &floorModel);
            sn_gl_draw(cube, &cubeModel);
            sn_gl_frameEnd();
        }
    }

    shutDown(SN_OK);
    return 0;
}
