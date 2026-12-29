# Scene

A scene is a set of lifecycle callbacks and the objects it owns. An object is a mesh plus a model matrix. A scene may also have a camera. `sn_scene_submitScene` queues both for the renderer ([GL](gl/README.md)).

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
| `void sn_scene_translateObject(snSceneObject *object, snVector3f offset)` | `T * model`: move along world axes. |
| `void sn_scene_rotateObjectX/Y/Z(snSceneObject *object, snFloat32 radians)` | `model * R`: turn in place about the object's own axis. |
| `void sn_scene_scaleObject(snSceneObject *object, snVector3f factors)` | `model * S`: scale in place along the object's own axes. |
| `void sn_scene_setObjectModel(snSceneObject *object, const snMat4f *model)` | Replace the model matrix (copied). `NULL` means identity. |
| `void sn_scene_getObjectModel(const snSceneObject *object, snMat4f *outModel)` | Copy the model matrix out. |
| `void sn_scene_setViewProjection(snScene *scene, const snMat4f *viewProj)` | Set the camera (copied). `NULL` returns to the default view. |
| `snError sn_scene_submitScene(const snScene *scene)` | Queue the camera and every object for the next frame. Stops at the first renderer error. `SN_ERR_GL_NOT_INITIALIZED` without a renderer, if there is anything to queue. |
| `void sn_scene_shutDown(void)` | Release the allocator reference. |

`examples/ex_scene_2cubes.c` shows the whole flow: two objects sharing one mesh, rotated every update by two parallel [jobs](pal/job.md).

## Ownership

- A scene owns its objects. `sn_scene_destroyScene` frees any that are left.
- An object borrows its mesh. The scene never destroys a mesh, so the mesh must outlive the object.

## Lifecycle

1. `on_start` runs inside `sn_scene_createScene` and may create objects. If it returns an error, the objects and the scene are freed. `on_shutDown` is not called.
2. `on_update` runs on each `sn_scene_updateScene`.
3. Each frame: update, `sn_scene_submitScene`, then `sn_gl_renderOneFrame`. Queueing is not part of the update, because a frame can be skipped.
4. `on_shutDown` runs inside `sn_scene_destroyScene`, while the objects are still valid. Its result is ignored.

## Known limitations

- A scene holds at most 65535 objects (`SN_ERR_CL_LIST_INSERT` beyond that).
- `sn_scene_destroyObject` is O(n) in the number of objects.
- `sn_scene_submitScene` allocates a list iterator on every call.
- A queued mesh must stay alive until the frame has ended.
- The model matrix is the only transform state. Scaling unevenly and then rotating shears the object: rotate first and scale last, or rebuild the matrix with `sn_scene_setObjectModel`.
- Many small incremental rotations accumulate rounding error. For long animations, rebuild the matrix from an angle.
- There are no functions to read or change an object's mesh.
- If `sn_scene_destroyScene` cannot allocate the list iterator, it logs an error and leaks the objects.
- `sn_scene_shutDown` does not destroy scenes. Destroy them first.
