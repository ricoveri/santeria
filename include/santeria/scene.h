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
// clang-format on

/**
 * @brief Opaque scene handle. Created with sn_scene_createScene().
 */
typedef struct snScene snScene;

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
    /** User-defined data associated with the scene. Opaque to the engine. */
    void* userData;
    /** Callback invoked to update the scene (see sn_scene_updateScene()). */
    snSceneUpdateFunc on_update;
    /** Callback invoked to start the scene (see sn_scene_startScene()). */
    snSceneStartFunc on_start;
    /** Callback invoked to shut down the scene (see
     * sn_scene_shutDownScene()). */
    snSceneShutDownFunc on_shutDown;
} snSceneCreateParams;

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
 * @brief Creates a scene from the given callbacks and user data.
 *
 * The scene subsystem must be initialized first.
 *
 * @param[out] outScene Receives the new scene handle.
 * @param params Scene creation parameters.
 * @return SN_OK on success.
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
 * @brief Starts a scene by invoking its `on_start` callback.
 *
 * @param scene Scene to start.
 * @return The result of `on_start`.
 */
void sn_scene_destroyScene(snScene* scene);

/**
 * @brief Shuts down the scene subsystem.
 *
 * Releases the stored allocator reference, which allows sn_scene_init() to be
 * called again. Does not free the allocator itself.
 */
void sn_scene_shutDown(void);

#endif /* SN_SCENE_H */
