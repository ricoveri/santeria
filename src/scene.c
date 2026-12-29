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
#include "santeria/gl/gl_core.h"
#include "santeria/gl/gl_mesh.h"
#include <stdint.h>
// clang-format on

/**
 * @brief An object placed in a scene.
 *
 * Drawn by sn_scene_submitScene().
 */
struct snSceneObject {
    const snGLMesh* mesh;  // Mesh to draw. Not owned by the object.
    snMat4f model;         // Model matrix: model space to world space.
};

/**
 * @brief Scene lifecycle callbacks.
 */
typedef struct snScene {
    snSceneUpdateFunc on_update;  // Callback invoked to update the scene.
    snSceneStartFunc on_start;    // Callback invoked to start the scene.
    snSceneShutDownFunc
        on_shutDown;     // Callback invoked to shut down the scene.
    snList* objects;     // List of objects in the scene.
    snMat4f viewProj;    // Camera, only used when hasViewProj is set.
    snBool hasViewProj;  // Whether a camera was set.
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
// Frees every object, the object list and the scene itself.
static void sn_scene_freeScene(snScene* scene) {
    // the list does not free its items, so free the objects first
    if (!sn_cl_listIsEmpty(scene->objects)) {
        snListIterator* iter = sn_cl_listIterBegin(scene->objects);
        if (iter == NULL) {
            SN_LOG_ERROR("Scene: no memory to free objects, leaking them");
        } else {
            for (; !sn_cl_listIterEnd(iter); sn_cl_listIterNext(iter)) {
                snSceneObject* object = sn_cl_listIterGet(iter);
                SN_MEM_FREE(g_scene_malloc, object);
            }
            SN_MEM_FREE(g_scene_malloc, iter);
        }
    }

    sn_cl_listDestroy(scene->objects);
    SN_MEM_FREE(g_scene_malloc, scene);
}

// ---------------------------------------------------------
snError sn_scene_createScene(snScene** outScene, snSceneCreateParams* params) {
    snError err;  // error code

    // sanity checks
    SN_ASSERT(outScene != NULL);
    SN_ASSERT(params != NULL);
    SN_ASSERT(g_scene_init == true);

    *outScene = NULL;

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

    // create the object list before on_start, which may add objects
    err = sn_cl_listNew(&scene->objects, g_scene_malloc);
    if (err != SN_OK) {
        SN_MEM_FREE(g_scene_malloc, scene);
        return err;
    }

    // execute on_start callback if provided
    if (scene->on_start != NULL) {
        err = scene->on_start(scene);
        if (err != SN_OK) {
            // free the scene memory if on_start fails
            sn_scene_freeScene(scene);
            return err;
        }
    }

    // return the scene handle
    *outScene = scene;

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

    // free the objects and the scene memory
    sn_scene_freeScene(scene);
}

// ---------------------------------------------------------
snError sn_scene_createObject(snSceneObject** outObject, snScene* scene,
                              const snSceneObjectCreateParams* params) {
    // sanity checks
    SN_ASSERT(outObject != NULL);
    SN_ASSERT(scene != NULL);
    SN_ASSERT(params != NULL);
    SN_ASSERT(params->mesh != NULL);

    *outObject = NULL;

    // the list counts its items in 16 bits and does not check for overflow
    if (sn_cl_listGetSize(scene->objects) == UINT16_MAX) {
        SN_RETURN_ERR(SN_ERR_CL_LIST_INSERT, "Scene: too many objects");
    }

    snSceneObject* object;
    snError err =
        sn_mem_malloc(g_scene_malloc, (void**)&object, sizeof(snSceneObject));
    if (err != SN_OK) {
        return err;
    }

    // The mesh is borrowed (only the pointer is kept), while the model matrix
    // is copied, so the caller's matrix need not outlive this call. Without one
    // the object gets identity: a zeroed matrix would collapse the mesh and
    // nothing would be drawn.
    object->mesh = params->mesh;
    if (params->model != NULL) {
        object->model = *params->model;
    } else {
        sn_math_mat4fIdentity(&object->model);
    }

    err = sn_cl_listInsert(scene->objects, object);
    if (err != SN_OK) {
        SN_MEM_FREE(g_scene_malloc, object);
        return err;
    }

    *outObject = object;
    return SN_OK;
}

// ---------------------------------------------------------
snError sn_scene_destroyObject(snScene* scene, snSceneObject* object) {
    // sanity checks
    SN_ASSERT(scene != NULL);
    SN_ASSERT(object != NULL);

    // only free an object that belongs to this scene
    snError err = sn_cl_listRemove(scene->objects, object);
    if (err != SN_OK) {
        SN_RETURN_ERR(err, "Scene: object is not in this scene");
    }

    SN_MEM_FREE(g_scene_malloc, object);
    return SN_OK;
}

// Applies `op` in the object's own space, before its current transform
static void sn_scene_applyLocal(snSceneObject* object, const snMat4f* op) {
    sn_math_mat4fMultiply(&object->model, &object->model, op);
}

// ---------------------------------------------------------
void sn_scene_translateObject(snSceneObject* object, snVector3f offset) {
    SN_ASSERT(object != NULL);

    // world axes: the translation goes on the left
    snMat4f op;
    sn_math_mat4fTranslate(&op, offset);
    sn_math_mat4fMultiply(&object->model, &op, &object->model);
}

// ---------------------------------------------------------
void sn_scene_rotateObjectX(snSceneObject* object, snFloat32 radians) {
    SN_ASSERT(object != NULL);

    snMat4f op;
    sn_math_mat4fRotateX(&op, radians);
    sn_scene_applyLocal(object, &op);
}

// ---------------------------------------------------------
void sn_scene_rotateObjectY(snSceneObject* object, snFloat32 radians) {
    SN_ASSERT(object != NULL);

    snMat4f op;
    sn_math_mat4fRotateY(&op, radians);
    sn_scene_applyLocal(object, &op);
}

// ---------------------------------------------------------
void sn_scene_rotateObjectZ(snSceneObject* object, snFloat32 radians) {
    SN_ASSERT(object != NULL);

    snMat4f op;
    sn_math_mat4fRotateZ(&op, radians);
    sn_scene_applyLocal(object, &op);
}

// ---------------------------------------------------------
void sn_scene_scaleObject(snSceneObject* object, snVector3f factors) {
    SN_ASSERT(object != NULL);

    snMat4f op;
    sn_math_mat4Scale(&op, factors);
    sn_scene_applyLocal(object, &op);
}

// ---------------------------------------------------------
void sn_scene_setObjectModel(snSceneObject* object, const snMat4f* model) {
    SN_ASSERT(object != NULL);

    if (model != NULL) {
        object->model = *model;
    } else {
        sn_math_mat4fIdentity(&object->model);
    }
}

// ---------------------------------------------------------
void sn_scene_getObjectModel(const snSceneObject* object, snMat4f* outModel) {
    SN_ASSERT(object != NULL);
    SN_ASSERT(outModel != NULL);

    *outModel = object->model;
}

// ---------------------------------------------------------
void sn_scene_setViewProjection(snScene* scene, const snMat4f* viewProj) {
    // sanity checks
    SN_ASSERT(scene != NULL);

    scene->hasViewProj = viewProj != NULL;
    if (viewProj != NULL) {
        scene->viewProj = *viewProj;
    }
}

// ---------------------------------------------------------
snError sn_scene_submitScene(const snScene* scene) {
    // sanity checks
    SN_ASSERT(scene != NULL);

    snError err = SN_OK;
    if (scene->hasViewProj) {
        err = sn_gl_setViewProjection(&scene->viewProj);
        if (err != SN_OK) {
            return err;
        }
    }
    if (sn_cl_listIsEmpty(scene->objects)) {
        return SN_OK;
    }

    snListIterator* iter = sn_cl_listIterBegin(scene->objects);
    if (iter == NULL) {
        SN_RETURN_ERR(SN_ERR_MEM_NULL, "Scene: no memory to submit objects");
    }
    for (; !sn_cl_listIterEnd(iter) && err == SN_OK; sn_cl_listIterNext(iter)) {
        const snSceneObject* object = sn_cl_listIterGet(iter);
        err = sn_gl_draw(object->mesh, &object->model);
    }
    SN_MEM_FREE(g_scene_malloc, iter);
    return err;
}

// ---------------------------------------------------------
void sn_scene_shutDown(void) {
    SN_LOG_INFO("Scene: shutting down subsystem");
    // reset global variables
    g_scene_malloc = NULL;  // reset scene memory allocator
    g_scene_init = false;   // mark the scene subsystem as not initialized
}
