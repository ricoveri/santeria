# Scene

A scene is a set of lifecycle callbacks and the objects it owns. An object is a mesh plus a model matrix. Nothing draws the objects yet.

| File | Role |
|------|------|
| `include/santeria/scene.h`, `src/scene.c` | The whole module |

## API

| Function | Behavior |
|----------|----------|
| `snError sn_scene_init(snSceneInitParams *params)` | Store the allocator used for all scene memory. Asserts on a second call without a shutdown. |
| `snError sn_scene_createScene(snScene **outScene, snSceneCreateParams *params)` | Create a scene with no objects, then run `on_start`. On failure `*outScene` is `NULL`. |
| `snError sn_scene_updateScene(snScene *scene, snFloat32 deltaTime)` | Run `on_update` and return its result. |
| `void sn_scene_destroyScene(snScene *scene)` | Run `on_shutDown`, then free the remaining objects and the scene. |
| `snError sn_scene_createObject(snSceneObject **outObject, snScene *scene, const snSceneObjectCreateParams *params)` | Create an object. `mesh` is required. `model` is copied; `NULL` means identity. |
| `snError sn_scene_destroyObject(snScene *scene, snSceneObject *object)` | Remove and free an object. `SN_ERR_CL_LIST_REMOVE` if it is not in `scene`. |
| `void sn_scene_shutDown(void)` | Release the allocator reference. |

## Ownership

- A scene owns its objects. `sn_scene_destroyScene` frees any that are left.
- An object borrows its mesh. The scene never destroys a mesh, so the mesh must outlive the object.

## Lifecycle

1. `on_start` runs inside `sn_scene_createScene` and may create objects. If it returns an error, the objects and the scene are freed. `on_shutDown` is not called.
2. `on_update` runs on each `sn_scene_updateScene`.
3. `on_shutDown` runs inside `sn_scene_destroyScene`, while the objects are still valid. Its result is ignored.

## Known limitations

- A scene holds at most 65535 objects (`SN_ERR_CL_LIST_INSERT` beyond that).
- `sn_scene_destroyObject` is O(n) in the number of objects.
- There are no functions to read or change an object's mesh or model matrix.
- If `sn_scene_destroyScene` cannot allocate the list iterator, it logs an error and leaks the objects.
- `sn_scene_shutDown` does not destroy scenes. Destroy them first.
