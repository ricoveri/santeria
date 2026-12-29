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
 * gl_mesh.h
 * ---------------
 * Renderer: meshes (static vertex and index geometry on the GPU)
 */

#ifndef SN_GL_MESH_H
#define SN_GL_MESH_H

#include <stddef.h>

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "santeria/error.h"
#include "santeria/math/math_color.h"
#include "santeria/math/math_vector.h"
#include "santeria/types.h"
// clang-format on

/**
 * @brief The maximum number of vertices in one mesh.
 *
 * Indices are 16-bit (`snUInt16`), so they can address at most 65536
 * vertices.
 */
enum { SN_GL_MESH_MAX_VERTICES = 65536 };

/**
 * @struct snGLVertex
 * @brief A mesh vertex. The layout is fixed: 36 bytes, with position at
 * offset 0, color at 12 and normal at 24.
 */
typedef struct snGLVertex {
    snVector3f position;  // model-space position
    snColor3f color;      // vertex color
    snVector3f normal;    // model-space normal
} snGLVertex;

SN_STATIC_ASSERT(sizeof(snGLVertex) == 36, "snGLVertex must be 36 bytes");
SN_STATIC_ASSERT(offsetof(snGLVertex, position) == 0,
                 "snGLVertex.position must be at offset 0");
SN_STATIC_ASSERT(offsetof(snGLVertex, color) == 12,
                 "snGLVertex.color must be at offset 12");
SN_STATIC_ASSERT(offsetof(snGLVertex, normal) == 24,
                 "snGLVertex.normal must be at offset 24");

/**
 * @typedef snGLMesh
 * @brief An opaque handle to geometry uploaded to the GPU.
 */
typedef struct snGLMesh snGLMesh;

/**
 * @struct snGLMeshNewParams
 * @brief Geometry for sn_gl_meshNew.
 *
 * Every 3 indices form one triangle; their order sets the winding used by
 * back-face culling. Front faces are counter-clockwise as seen from outside
 * the mesh: for a triangle (a, b, c), cross(b - a, c - a) points outward
 * (right-hand rule, in the right-handed Y-up world of the math module).
 * Triangles seen from their back are not drawn. The arrays are copied: the
 * caller may free them once sn_gl_meshNew returns.
 */
typedef struct snGLMeshNewParams {
    const snGLVertex* vertices;  // vertex array
    snUInt32 vertexCount;        // 1..SN_GL_MESH_MAX_VERTICES
    const snUInt16* indices;     // index array
    snUInt32 indexCount;         // > 0, multiple of 3, each < vertexCount
} snGLMeshNewParams;

/**
 * @brief Creates a mesh and uploads its geometry to device-local GPU memory.
 *
 * Both arrays go through one staging upload. The call blocks until the upload
 * is done. Call it from the thread that renders, after sn_gl_init.
 *
 * @param mesh Receives the new mesh. Set to NULL on failure: a failed call
 * leaves nothing allocated.
 * @param params The geometry.
 * @return SN_OK on success. SN_ERR_GL_NOT_INITIALIZED before sn_gl_init.
 * SN_ERR_GL_MESH_INVALID when the counts are out of range, an array is NULL
 * or an index is not below vertexCount. SN_ERR_VK_BUFFER_CREATE,
 * SN_ERR_VK_MEMORY_ALLOC or SN_ERR_VK_BUFFER_UPLOAD when the GPU side fails.
 */
snError sn_gl_meshNew(snGLMesh** mesh, const snGLMeshNewParams* params);

/**
 * @brief Destroys a mesh and frees its GPU memory.
 *
 * Waits for the GPU to go idle first, so the mesh may still be referenced by
 * frames in flight. A mesh queued with sn_gl_draw must not be destroyed until
 * that frame has ended. Every mesh must be destroyed before sn_gl_shutDown.
 *
 * @param mesh The mesh to destroy. NULL is ignored.
 */
void sn_gl_meshDestroy(snGLMesh* mesh);

#endif  // SN_GL_MESH_H
