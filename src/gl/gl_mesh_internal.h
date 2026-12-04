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
 * gl_mesh_internal.h
 * ---------------
 * Renderer: mesh layout shared between the GL modules. Not part of the
 * public API: callers only see the opaque snGLMesh handle.
 */

#ifndef SN_GL_MESH_INTERNAL_H
#define SN_GL_MESH_INTERNAL_H

#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "santeria/gl/gl_mesh.h"
#include "santeria/types.h"
// clang-format on

// A mesh: one device-local vertex buffer and one device-local index buffer
struct snGLMesh {
    VkBuffer vertexBuffer;        // vertex buffer (VERTEX_BUFFER)
    VkDeviceMemory vertexMemory;  // memory bound to vertexBuffer
    VkBuffer indexBuffer;         // index buffer (INDEX_BUFFER, uint16)
    VkDeviceMemory indexMemory;   // memory bound to indexBuffer
    snUInt32 vertexCount;         // number of vertices
    snUInt32 indexCount;          // number of indices (3 per triangle)
};

#endif  // SN_GL_MESH_INTERNAL_H
