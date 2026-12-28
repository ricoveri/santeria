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
 * scene.h
 * ---------------
 * Scene management
 */

#ifndef SN_SCENE_H
#define SN_SCENE_H

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/math/math_matrix.h"
#include "santeria/math/math_vector.h"
// clang-format on

/**
 * @brief Opaque scene handle. Created with sn_scene_createScene().
 */
typedef struct snScene snScene;

/**
 * @brief Opaque scene object handle. Created with sn_scene_createObject().
 *
 * An object belongs to one scene, which frees it.
 */
typedef struct snSceneObject snSceneObject;

/**
 * @brief Callback invoked to update a scene.
 *
 * @param scene Scene being updated.
 * @param deltaTime Time elapsed since the previous update.
 * @return Result of the update operation.
 */
typedef snError (*snSceneUpdateFunc)(snScene* scene, snFloat32 deltaTime);

/**
 * @brief Callback invoked to initialize a scene.
 *
 * @param scene Scene being initialized.
 * @return Result of the initialization operation.
 */
typedef snError (*snSceneStartFunc)(snScene* scene);

/**
 * @brief Callback invoked to shut down a scene.
 *
 * @param scene Scene being shut down.
 * @return Result of the shutdown operation.
 */
typedef snError (*snSceneShutDownFunc)(snScene* scene);

/**
 * @brief Parameters for initializing the scene subsystem.
 */
typedef struct snSceneInitParams {
    /** Allocator used for all scene memory. Must not be NULL. The scene
     * subsystem keeps the pointer; it must outlive the subsystem. */
    snMemoryAllocator* allocator;
} snSceneInitParams;

/**
 * @brief Parameters for creating a scene.
 */
typedef struct snSceneCreateParams {
    /** Callback invoked to update the scene (see sn_scene_updateScene()). */
    snSceneUpdateFunc on_update;
    /** Callback invoked to start the scene (see sn_scene_startScene()). */
    snSceneStartFunc on_start;
    /** Callback invoked to shut down the scene (see
     * sn_scene_shutDownScene()). */
    snSceneShutDownFunc on_shutDown;
} snSceneCreateParams;

/**
 * @brief Parameters for creating a scene object.
 */
typedef struct snSceneObjectCreateParams {
    /** Mesh of the object. Must not be NULL. Borrowed: the scene never
     * destroys it, so it must outlive the object. */
    const snGLMesh* mesh;
    /** Model matrix (model space to world space). Copied. NULL means
     * identity. */
    const snMat4f* model;
} snSceneObjectCreateParams;

/**
 * @brief Initializes the scene subsystem.
 *
 * Stores the allocator for later use. Must be called once, and not again
 * until sn_scene_shutDown() has run. Asserts if `params` or
 * `params->allocator` is NULL, or if the subsystem is already initialized.
 *
 * @param params Initialization parameters.
 * @return SN_OK on success.
 */
snError sn_scene_init(snSceneInitParams* params);

/**
 * @brief Creates a scene from the given callbacks.
 *
 * The scene subsystem must be initialized first. The scene starts with no
 * objects; `on_start` runs before this returns and may create some. If it
 * fails, the scene and its objects are freed.
 *
 * @param[out] outScene Receives the new scene handle. Set to NULL on failure.
 * @param params Scene creation parameters.
 * @return SN_OK on success, SN_ERR_MEM_NULL or SN_ERR_CL_LIST_NEW when
 * allocation fails, or the error returned by `on_start`.
 */
snError sn_scene_createScene(snScene** outScene, snSceneCreateParams* params);

/**
 * @brief Updates a scene by invoking its `on_update` callback.
 *
 * @param scene Scene to update.
 * @param deltaTime Time elapsed since the previous update.
 * @return The result of `on_update`.
 */
snError sn_scene_updateScene(snScene* scene, snFloat32 deltaTime);

/**
 * @brief Destroys a scene and every object left in it.
 *
 * Invokes `on_shutDown` first, while the objects are still valid. Meshes are
 * not destroyed.
 *
 * @param scene Scene to destroy. Must not be NULL.
 */
void sn_scene_destroyScene(snScene* scene);

/**
 * @brief Creates an object in a scene.
 *
 * @param[out] outObject Receives the new object. Set to NULL on failure.
 * @param scene Scene that owns the object.
 * @param params Object creation parameters.
 * @return SN_OK on success, SN_ERR_MEM_NULL when allocation fails, or
 * SN_ERR_CL_LIST_INSERT when the object cannot be added to the scene (which
 * holds at most 65535 objects).
 */
snError sn_scene_createObject(snSceneObject** outObject, snScene* scene,
                              const snSceneObjectCreateParams* params);

/**
 * @brief Removes an object from its scene and frees it.
 *
 * @param scene Scene that owns the object.
 * @param object Object to destroy.
 * @return SN_OK on success, or SN_ERR_CL_LIST_REMOVE if the object is not in
 * this scene, in which case nothing is freed.
 */
snError sn_scene_destroyObject(snScene* scene, snSceneObject* object);

/*
 * Object transforms.
 *
 * The model matrix is the only transform state of an object, and changes to
 * it show up at the next sn_scene_submitScene(). Two consequences: scaling
 * unevenly and then rotating shears the object (rotate first, scale last), and
 * many small incremental rotations accumulate rounding error (for long
 * animations, rebuild the matrix and use sn_scene_setObjectModel()).
 */

/**
 * @brief Moves an object along the world axes: `model = T * model`.
 *
 * @param object Object to move. Must not be NULL.
 * @param offset World-space offset.
 */
void sn_scene_translateObject(snSceneObject* object, snVector3f offset);

/**
 * @brief Turns an object in place about its own X axis: `model = model * R`.
 *
 * @param object Object to rotate. Must not be NULL.
 * @param radians Angle, with the sign convention of sn_math_mat4fRotateX().
 */
void sn_scene_rotateObjectX(snSceneObject* object, snFloat32 radians);

/** @brief Like sn_scene_rotateObjectX(), about the object's own Y axis. */
void sn_scene_rotateObjectY(snSceneObject* object, snFloat32 radians);

/** @brief Like sn_scene_rotateObjectX(), about the object's own Z axis. */
void sn_scene_rotateObjectZ(snSceneObject* object, snFloat32 radians);

/**
 * @brief Scales an object in place along its own axes: `model = model * S`.
 *
 * @param object Object to scale. Must not be NULL.
 * @param factors Scale factor per axis.
 */
void sn_scene_scaleObject(snSceneObject* object, snVector3f factors);

/**
 * @brief Replaces the model matrix of an object.
 *
 * @param object Object to change. Must not be NULL.
 * @param model Model matrix. Copied. NULL means identity.
 */
void sn_scene_setObjectModel(snSceneObject* object, const snMat4f* model);

/**
 * @brief Reads the model matrix of an object.
 *
 * @param object Object to read. Must not be NULL.
 * @param[out] outModel Receives a copy of the matrix. Must not be NULL.
 */
void sn_scene_getObjectModel(const snSceneObject* object, snMat4f* outModel);

/**
 * @brief Sets the camera of a scene.
 *
 * @param scene Scene to change.
 * @param viewProj View-projection matrix (see sn_gl_setViewProjection()).
 * Copied. NULL goes back to the renderer's default view.
 */
void sn_scene_setViewProjection(snScene* scene, const snMat4f* viewProj);

/**
 * @brief Queues the camera and every object of a scene for the next frame.
 *
 * Call it after sn_scene_updateScene() and before sn_gl_renderOneFrame(). The
 * meshes must stay alive until that frame has ended.
 *
 * @param scene Scene to submit.
 * @return SN_OK on success, SN_ERR_MEM_NULL when allocation fails, or the
 * error of the first renderer call that fails.
 */
snError sn_scene_submitScene(const snScene* scene);

/**
 * @brief Shuts down the scene subsystem.
 *
 * Releases the stored allocator reference, which allows sn_scene_init() to be
 * called again. Does not free the allocator itself.
 */
void sn_scene_shutDown(void);

#endif /* SN_SCENE_H */
