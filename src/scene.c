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
 * scene.c
 * ---------------
 * Scene management
 */

// clang-format off
#include "santeria/scene.h"
#include "santeria/log.h"
#include "santeria/memory/memory.h"
#include "santeria/math/math_matrix.h"
#include "santeria/collection/cl_list.h"
#include "santeria/gl/gl_mesh.h"
// clang-format on

/**
 * @brief An object placed in a scene.
 *
 * Nothing in the engine creates or reads it yet.
 */
typedef struct snSceneObject {
    const snGLMesh* mesh;  // Mesh to draw. Not owned by the object.
    snMat4f model;         // Model matrix: model space to world space.
} snSceneObject;

/**
 * @brief Scene lifecycle callbacks.
 */
typedef struct snScene {
    snSceneUpdateFunc on_update;  // Callback invoked to update the scene.
    snSceneStartFunc on_start;    // Callback invoked to start the scene.
    snSceneShutDownFunc
        on_shutDown;  // Callback invoked to shut down the scene.
    snList* objects;  // List of objects in the scene.
} snScene;

static snMemoryAllocator* g_scene_malloc = NULL;  // scene memory allocator
static snBool g_scene_init = false;  // scene subsystem initialization flag

// ---------------------------------------------------------
snError sn_scene_init(snSceneInitParams* params) {
    // sanity checks
    SN_ASSERT(params != NULL);
    SN_ASSERT(params->allocator != NULL);
    SN_ASSERT(g_scene_malloc == NULL);
    SN_ASSERT(g_scene_init == false);

    SN_LOG_INFO("Scene: initializing subsystem");

    // set up memory allocator
    g_scene_malloc = params->allocator;

    // mark the scene subsystem as initialized
    g_scene_init = true;

    return SN_OK;
}

// ---------------------------------------------------------
snError sn_scene_createScene(snScene** outScene, snSceneCreateParams* params) {
    snError err;  // error code

    // sanity checks
    SN_ASSERT(outScene != NULL);
    SN_ASSERT(params != NULL);
    SN_ASSERT(g_scene_init == true);

    // allocate memory for the scene
    snScene* scene;
    err = sn_mem_malloc(g_scene_malloc, (void**)&scene, sizeof(snScene));
    if (err != SN_OK) {
        return err;
    }

    // zero out the memory
    SN_MEM_ZERO(scene, sizeof(snScene));

    // initialize the scene
    scene->on_update = params->on_update;
    scene->on_start = params->on_start;
    scene->on_shutDown = params->on_shutDown;

    // return the scene handle
    *outScene = scene;

    // execute on_start callback if provided
    if (scene->on_start != NULL) {
        err = scene->on_start(scene);
        if (err != SN_OK) {
            // free the scene memory if on_start fails
            SN_MEM_FREE(g_scene_malloc, scene);
            return err;
        }
    }

    return SN_OK;
}

// ---------------------------------------------------------
snError sn_scene_updateScene(snScene* scene, snFloat32 deltaTime) {
    // sanity checks
    SN_ASSERT(scene != NULL);

    // execute on_update callback if provided
    if (scene->on_update != NULL) {
        return scene->on_update(scene, deltaTime);
    }

    return SN_OK;
}

// ---------------------------------------------------------
void sn_scene_destroyScene(snScene* scene) {
    // sanity checks
    SN_ASSERT(scene != NULL);

    // execute on_shutDown callback if provided
    if (scene->on_shutDown != NULL) {
        scene->on_shutDown(scene);
    }

    // free the scene memory
    SN_MEM_FREE(g_scene_malloc, scene);
}

// ---------------------------------------------------------
void sn_scene_shutDown(void) {
    SN_LOG_INFO("Scene: shutting down subsystem");
    // reset global variables
    g_scene_malloc = NULL;  // reset scene memory allocator
    g_scene_init = false;   // mark the scene subsystem as not initialized
}
