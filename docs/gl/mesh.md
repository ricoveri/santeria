# Meshes

A mesh is static geometry on the GPU: one device-local vertex buffer and one device-local index buffer. The geometry is uploaded once, when the mesh is created, and never changes. The pipeline reads `snGLVertex` through its vertex input state. Draw a mesh with `sn_gl_draw` inside a frame ([frame submission](README.md#frame-submission)); the model matrix is passed per draw, so the mesh itself holds no transform.

| Header | Sources |
|--------|---------|
| `santeria/gl/gl_mesh.h` | `src/gl/gl_mesh.c`, `src/gl/vk/vk_buffer.{h,c}` |

Normals (`snGLVertex.normal`) are model-space and should be unit length. The lighting shader transforms them to world space and normalizes the result; a zero or wrong normal lights the surface wrongly (see [lighting](lighting.md)).

## API

```c
enum { SN_GL_MESH_MAX_VERTICES = 65536 };

typedef struct snGLVertex {
    snVector3f position;  // offset 0
    snColor3f  color;     // offset 12
    snVector3f normal;    // offset 24
} snGLVertex;             // 36 bytes

typedef struct snGLMesh snGLMesh;  // opaque

typedef struct snGLMeshNewParams {
    const snGLVertex *vertices;
    snUInt32          vertexCount;  // 1..SN_GL_MESH_MAX_VERTICES
    const snUInt16   *indices;
    snUInt32          indexCount;   // > 0, multiple of 3, each < vertexCount
} snGLMeshNewParams;

snError sn_gl_meshNew(snGLMesh **mesh, const snGLMeshNewParams *params);
void    sn_gl_meshDestroy(snGLMesh *mesh);
```

```c
snGLMesh *quad = NULL;
snError err = sn_gl_meshNew(&quad, &(snGLMeshNewParams){
                                       .vertices = quadVertices,
                                       .vertexCount = 4,
                                       .indices = quadIndices,
                                       .indexCount = 6,
                                   });
// ...
sn_gl_meshDestroy(quad);
```

### Vertex layout

The layout is fixed; callers cannot describe their own. `SN_STATIC_ASSERT`s in the header pin the size (36 bytes) and the offsets (0, 12, 24), so a padding change fails the build rather than corrupting the GPU input.

### Indices

Indices are `snUInt16` (`VK_INDEX_TYPE_UINT16`), so a mesh addresses at most 65 536 vertices. Every 3 indices form one triangle, and their order sets the winding used by back-face culling. **Winding convention:** front faces are counter-clockwise as seen from outside the mesh. For a triangle `(a, b, c)`, `cross(b - a, c - a)` points outward (right-hand rule, in the right-handed Y-up world of [Math](../Math.md)). This is the usual convention of OpenGL, glTF and Blender exports. The pipeline uses `VK_FRONT_FACE_COUNTER_CLOCKWISE` with back-face culling, so triangles seen from their back are not drawn. The same holds without a camera: GL's default view uses the same axes (see `ex_gl_triangle`, indices `{0, 2, 1}`).

## `sn_gl_meshNew`

1. Asserts `mesh` and `params` (programmer errors). Sets `*mesh = NULL`.
2. Returns `SN_ERR_GL_NOT_INITIALIZED` unless `sn_gl_init` completed successfully.
3. Validates the input and returns `SN_ERR_GL_MESH_INVALID` on the first problem. The last-error message names it:
   - `vertices` or `indices` is `NULL`;
   - `vertexCount` is 0 or above `SN_GL_MESH_MAX_VERTICES`;
   - `indexCount` is 0 or not a multiple of 3;
   - an index is `>= vertexCount` (the message gives its position and value). Every index is scanned.
4. Allocates the `snGLMesh` struct with the allocator passed to `sn_gl_init`. Callers do not pass one. The struct is defined in `src/gl/gl_mesh_internal.h`, visible to the GL modules that draw; callers only ever hold the opaque handle.
5. Uploads the geometry (below).

The arrays are copied: the caller may free them as soon as the call returns. A failed call leaves nothing allocated and `*mesh` stays `NULL`.

### Upload path

| Buffer | Usage | Memory | Lifetime |
|--------|-------|--------|----------|
| Staging | `TRANSFER_SRC` | `HOST_VISIBLE \| HOST_COHERENT` | During the call |
| Vertex | `VERTEX_BUFFER \| TRANSFER_DST` | `DEVICE_LOCAL` | Until destroy |
| Index | `INDEX_BUFFER \| TRANSFER_DST` | `DEVICE_LOCAL` | Until destroy |

The staging buffer holds the vertices followed by the indices. Both copies are recorded into one one-shot command buffer from the renderer's command pool, submitted to the graphics queue, and waited on with `vkQueueWaitIdle`. The call therefore **blocks** until the upload finishes; meshes are meant to be created at load time, not per frame.

## `sn_gl_meshDestroy`

`NULL` is ignored. Otherwise it calls `vkDeviceWaitIdle` (a frame in flight may still read the buffers), destroys both buffers, frees their memory and frees the struct. Deferring deletion until the frames using a mesh have finished is a later optimization.

## Rules

- **Thread:** call both functions from the thread that renders. The command pool they use is not thread-safe.
- **Lifetime:** destroy every mesh before `sn_gl_shutDown`. The buffers belong to the logical device, which shutdown destroys.

## Errors

| Code | When |
|------|------|
| `SN_ERR_GL_NOT_INITIALIZED` | `sn_gl_meshNew` before `sn_gl_init` (or after `sn_gl_shutDown`) |
| `SN_ERR_GL_MESH_INVALID` | Input checks in step 3 |
| `SN_ERR_VK_BUFFER_CREATE` | `vkCreateBuffer` failed |
| `SN_ERR_VK_MEMORY_ALLOC` | No memory type with the required properties, or `vkAllocateMemory` / `vkBindBufferMemory` failed |
| `SN_ERR_VK_BUFFER_UPLOAD` | Mapping the staging buffer, or allocating, recording, submitting or waiting on the upload command buffer failed |
| Allocator errors | Allocating the `snGLMesh` struct failed |

## Internal: `vk_buffer`

Stateless helpers; the caller owns every handle.

```c
snError sn_vk_buffer_create(const snVkBufferCreateParams *params, VkBuffer *buffer, VkDeviceMemory *memory);
void    sn_vk_buffer_destroy(VkDevice device, VkBuffer *buffer, VkDeviceMemory *memory);
snError sn_vk_buffer_copy(const snVkBufferCopyParams *params);
```

- `create` picks the first memory type allowed by the buffer's requirements that has all of `memoryProperties`, then allocates and binds. On failure nothing is left allocated and both handles are `VK_NULL_HANDLE`.
- `destroy` accepts `VK_NULL_HANDLE` for either handle and resets both.
- `copy` takes a source buffer and an array of `{dst, srcOffset, size}` copies (each written at offset 0 of its destination), records them all into one one-shot command buffer, submits to the given queue and waits for it to go idle.

## Testing

`test/t_gl_mesh.c` brings up PAL and the renderer once (it opens a window), then covers creation, the vertex limit, every rejected input and destroying `NULL`. In CI it runs under `xvfb` with lavapipe (software Vulkan).
