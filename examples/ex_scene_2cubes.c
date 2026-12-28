/*
 * ex_scene_2cubes.c
 * ---------------
 * ex_gl_2cubes rebuilt on the scene API: one cube mesh shared by two scene
 * objects, one behind the other, spinning in opposite directions. The objects
 * are placed and rotated with the sn_scene_* transform calls, and each frame
 * the scene is updated, submitted and rendered.
 *
 * The two rotations of each update run as parallel jobs. That is far more
 * machinery than two matrix multiplications need: it is here to show how an
 * update can fan work out to jobs and wait for it.
 */

#include <stdio.h>

#include "santeria/error.h"
#include "santeria/gl/gl_core.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/log.h"
#include "santeria/math/math_color.h"
#include "santeria/math/math_matrix.h"
#include "santeria/math/math_numbers.h"
#include "santeria/math/math_vector.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"
#include "santeria/pal/pal_job.h"
#include "santeria/pal/pal_time.h"
#include "santeria/scene.h"
#include "santeria/types.h"

// FIXME: the window size is fixed in gl_core.c. Once the viewport size can
// be queried, the projection's aspect ratio should follow it.
#define WINDOW_WIDTH 800.0F
#define WINDOW_HEIGHT 600.0F

// Spin speed in degrees per second, about each cube's own vertical axis. A
// positive angle about Y turns counter-clockwise as seen from above, which
// moves the face nearest the camera to the right. The near cube spins at
// +SPIN (front face moving right), the far one at -SPIN (moving left).
#define SPIN_DEGREES_PER_SECOND 6.0F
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

// Scene callbacks only receive the scene, so the objects are kept here
static snSceneObject* nearCube = NULL;
static snSceneObject* farCube = NULL;

// One job per cube. Each job touches only its own object, so they can run at
// the same time without locking
enum { JOB_ROTATE_NEAR = 1, JOB_ROTATE_FAR = 2, JOB_WORKERS = 2 };

typedef struct {
    snSceneObject* object;
    snFloat32 radians;
} rotateArgs;

// Job data must outlive the job, so it is not on a stack
static rotateArgs nearRotation;
static rotateArgs farRotation;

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
// Creates a cube object, tilted and turned as in ex_gl_2cubes:
// model = T * Rx(35) * Ry(45). Translation follows the world axes, rotations
// the object's own, so each call adds to the right of the previous one.
static snError createCubeObject(snSceneObject** object, snScene* scene,
                                snVector3f position) {
    snError err = sn_scene_createObject(
        object, scene, &(snSceneObjectCreateParams){.mesh = cube});
    if (err != SN_OK) {
        return err;
    }

    sn_scene_translateObject(*object, position);
    sn_scene_rotateObjectX(*object, sn_math_degToRad(35.0F));
    sn_scene_rotateObjectY(*object, sn_math_degToRad(45.0F));
    return SN_OK;
}

// ---------------------------------------------------------
static snError onStart(snScene* scene) {
    // Camera: 3 units in front of the origin, looking at it, through a 60
    // degree lens
    snMat4f view;
    snMat4f proj;
    snMat4f viewProj;
    sn_math_mat4fLookAt(&view, (snVector3f){0.0F, 0.0F, 3.0F},
                        (snVector3f){0.0F, 0.0F, 0.0F},
                        (snVector3f){0.0F, 1.0F, 0.0F});
    sn_math_mat4fPerspective(&proj, sn_math_degToRad(60.0F),
                             WINDOW_WIDTH / WINDOW_HEIGHT, 0.1F, 100.0F);
    sn_math_mat4fViewProjection(&viewProj, &view, &proj);
    sn_scene_setViewProjection(scene, &viewProj);

    // The near cube sits a little left of and below the origin; the far one 2
    // units further away, up and to the right, so its lower-left part hides
    // behind the near cube
    snError err =
        createCubeObject(&nearCube, scene, (snVector3f){-0.4F, -0.2F, 0.0F});
    if (err != SN_OK) {
        return err;
    }
    return createCubeObject(&farCube, scene, (snVector3f){0.6F, 0.4F, -2.0F});
}

// ---------------------------------------------------------
static void rotateJob(snJobContext* context) {
    const rotateArgs* args = context->data;
    sn_scene_rotateObjectY(args->object, args->radians);
}

// ---------------------------------------------------------
// The same spin in opposite directions, each cube about its own vertical axis.
// Both rotations are done when this returns, so the objects are safe to submit
static snError onUpdate(snScene* scene, snFloat32 deltaTime) {
    (void)scene;

    snFloat32 step = sn_math_degToRad(SPIN_DEGREES_PER_SECOND) * deltaTime;
    nearRotation = (rotateArgs){.object = nearCube, .radians = step};
    farRotation = (rotateArgs){.object = farCube, .radians = -step};

    snError err = sn_job_schedule(&(snJobScheduleParams){
        .func = rotateJob,
        .id = JOB_ROTATE_NEAR,
        .name = "rotate near",
        .data = &nearRotation,
    });
    if (err == SN_OK) {
        err = sn_job_schedule(&(snJobScheduleParams){
            .func = rotateJob,
            .id = JOB_ROTATE_FAR,
            .name = "rotate far",
            .data = &farRotation,
        });
    }

    // Wait even if scheduling failed: the first job may be running. An ID that
    // was never scheduled counts as finished
    snError waitErr = sn_job_waitFor(2, JOB_ROTATE_NEAR, JOB_ROTATE_FAR);
    return err != SN_OK ? err : waitErr;
}

// ---------------------------------------------------------
// Runs until a quit event or an error
static snError run(snScene* scene) {
    snPALEvent event;
    snUInt64 lastNS = sn_time_getTicksNS();

    while (true) {
        sn_pal_pollEvents(&event);
        if (event == SN_PAL_EVT_QUIT) {
            return SN_OK;
        }

        snUInt64 now = sn_time_getTicksNS();
        snFloat32 deltaTime =
            (snFloat32)((double)(now - lastNS) / NS_PER_SECOND);
        lastNS = now;

        snError err = sn_scene_updateScene(scene, deltaTime);
        if (err == SN_OK) {
            err = sn_scene_submitScene(scene);
        }
        if (err == SN_OK) {
            err = sn_gl_renderOneFrame();
        }
        if (err != SN_OK) {
            return err;
        }
    }
}

// ---------------------------------------------------------
static void shutDown(snError err) {
    // Print the error message before anything else can replace it
    if (err != SN_OK) {
        printf("Error: %s\n", sn_err_getLastError());
    }

    sn_scene_shutDown();

    // Stops and joins the workers. Safe even if the job system never started
    sn_job_shutDown();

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
}

// ---------------------------------------------------------
int main(void) {
    snError err;

    // The workers log every job at debug level, twice per frame here
    sn_log_setLevel(SN_LOG_LEVEL_INFO);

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

    // Start the job system: the workers sleep until onUpdate gives them work
    err = sn_job_init(&(snJobInitParams){
        .num_workers = JOB_WORKERS,
        .job_malloc = allocator,
        .threadpool_malloc = allocator,
    });
    if (err == SN_OK) {
        err = sn_job_start();
    }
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

    // Upload the cube to the GPU, before the scene creates objects with it
    err = createCube();
    if (err != SN_OK) {
        shutDown(err);
        return -1;
    }

    // Initialize the scene subsystem and create the scene
    err = sn_scene_init(&(snSceneInitParams){.allocator = allocator});
    if (err != SN_OK) {
        shutDown(err);
        return -1;
    }
    snScene* scene = NULL;
    err = sn_scene_createScene(&scene, &(snSceneCreateParams){
                                           .on_start = onStart,
                                           .on_update = onUpdate,
                                       });
    if (err != SN_OK) {
        shutDown(err);
        return -1;
    }

    err = run(scene);

    // Frees the objects too
    sn_scene_destroyScene(scene);
    shutDown(err);
    return err == SN_OK ? 0 : -1;
}
