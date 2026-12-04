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
 * gl_mesh.c
 * ---------------
 * Renderer: meshes (static vertex and index geometry on the GPU)
 */

#include <stddef.h>
#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "gl/gl_internal.h"
#include "gl/vk/vk_buffer.h"
#include "gl/vk/vk_command.h"
#include "gl/vk/vk_devices.h"
#include "santeria/error.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/log.h"
#include "santeria/memory/memory.h"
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

// Checks the geometry. Returns SN_ERR_GL_MESH_INVALID with a message naming
// the first problem found.
static snError sn_gl_meshValidate(const snGLMeshNewParams* params) {
    if (params->vertices == NULL) {
        SN_RETURN_ERR(SN_ERR_GL_MESH_INVALID, "gl: mesh vertices are NULL");
    }
    if (params->indices == NULL) {
        SN_RETURN_ERR(SN_ERR_GL_MESH_INVALID, "gl: mesh indices are NULL");
    }
    if (params->vertexCount == 0 ||
        params->vertexCount > SN_GL_MESH_MAX_VERTICES) {
        SN_RETURN_ERR(SN_ERR_GL_MESH_INVALID,
                      "gl: mesh vertexCount %u is outside 1..%u",
                      params->vertexCount, (unsigned)SN_GL_MESH_MAX_VERTICES);
    }
    if (params->indexCount == 0 || params->indexCount % 3 != 0) {
        SN_RETURN_ERR(SN_ERR_GL_MESH_INVALID,
                      "gl: mesh indexCount %u is not a positive multiple of 3",
                      params->indexCount);
    }
    for (snUInt32 i = 0; i < params->indexCount; i++) {
        if (params->indices[i] >= params->vertexCount) {
            SN_RETURN_ERR(SN_ERR_GL_MESH_INVALID,
                          "gl: mesh index %u at position %u is not below "
                          "vertexCount %u",
                          (unsigned)params->indices[i], i, params->vertexCount);
        }
    }
    return SN_OK;
}

// Frees the GPU buffers of a mesh. The GPU must no longer use them.
static void sn_gl_meshReleaseBuffers(VkDevice device, snGLMesh* mesh) {
    sn_vk_buffer_destroy(device, &mesh->vertexBuffer, &mesh->vertexMemory);
    sn_vk_buffer_destroy(device, &mesh->indexBuffer, &mesh->indexMemory);
}

// Vulkan flag bits are int enum constants, so OR-ing them trips the
// signed-bitwise check even though the values are plain bit masks.
// NOLINTBEGIN(bugprone-signed-bitwise)

// Creates the device-local buffers of a mesh and uploads the geometry into
// them through one staging buffer. On failure the caller releases whatever
// buffers were created.
static snError sn_gl_meshUpload(snGLMesh* mesh,
                                const snGLMeshNewParams* params) {
    VkDevice device = sn_vk_dev_getLogicalDevice();
    VkPhysicalDevice physicalDevice = sn_vk_dev_getPhysicalDevice();
    VkDeviceSize vertexBytes =
        (VkDeviceSize)params->vertexCount * sizeof(snGLVertex);
    VkDeviceSize indexBytes =
        (VkDeviceSize)params->indexCount * sizeof(snUInt16);

    // Staging buffer: vertices first, then indices
    VkBuffer staging = VK_NULL_HANDLE;
    VkDeviceMemory stagingMemory = VK_NULL_HANDLE;
    snError err = sn_vk_buffer_create(
        &(snVkBufferCreateParams){
            .device = device,
            .physicalDevice = physicalDevice,
            .size = vertexBytes + indexBytes,
            .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
            .memoryProperties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
        },
        &staging, &stagingMemory);
    if (err != SN_OK) {
        return err;
    }

    void* mapped = NULL;
    VkResult res = vkMapMemory(device, stagingMemory, 0,
                               vertexBytes + indexBytes, 0, &mapped);
    if (res != VK_SUCCESS) {
        sn_vk_buffer_destroy(device, &staging, &stagingMemory);
        SN_RETURN_ERR(SN_ERR_VK_BUFFER_UPLOAD,
                      "gl: failed to map the mesh staging buffer: %s",
                      string_VkResult(res));
    }
    SN_MEM_COPY(mapped, params->vertices, (size_t)vertexBytes);
    SN_MEM_COPY((snUInt8*)mapped + vertexBytes, params->indices,
                (size_t)indexBytes);
    vkUnmapMemory(device, stagingMemory);

    // Device-local destination buffers
    err = sn_vk_buffer_create(
        &(snVkBufferCreateParams){
            .device = device,
            .physicalDevice = physicalDevice,
            .size = vertexBytes,
            .usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT |
                     VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            .memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
        },
        &mesh->vertexBuffer, &mesh->vertexMemory);
    if (err == SN_OK) {
        err = sn_vk_buffer_create(
            &(snVkBufferCreateParams){
                .device = device,
                .physicalDevice = physicalDevice,
                .size = indexBytes,
                .usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT |
                         VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                .memoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
            },
            &mesh->indexBuffer, &mesh->indexMemory);
    }

    // One submission copies both
    if (err == SN_OK) {
        const snVkBufferCopy copies[] = {
            {.dst = mesh->vertexBuffer, .srcOffset = 0, .size = vertexBytes},
            {
                .dst = mesh->indexBuffer,
                .srcOffset = vertexBytes,
                .size = indexBytes,
            },
        };
        err = sn_vk_buffer_copy(&(snVkBufferCopyParams){
            .device = device,
            .commandPool = sn_vk_command_getCommandPool(),
            .queue = sn_vk_dev_getGraphicsQueue(),
            .src = staging,
            .copies = copies,
            .copyCount = 2,
        });
    }

    // The copy has finished (or never ran): the staging buffer can go
    sn_vk_buffer_destroy(device, &staging, &stagingMemory);
    return err;
}

// NOLINTEND(bugprone-signed-bitwise)

// ---------------------------------------------------------
snError sn_gl_meshNew(snGLMesh** mesh, const snGLMeshNewParams* params) {
    SN_ASSERT(mesh != NULL);
    SN_ASSERT(params != NULL);

    *mesh = NULL;

    if (!sn_gl_isInitialized()) {
        SN_RETURN_ERR(SN_ERR_GL_NOT_INITIALIZED,
                      "gl: sn_gl_meshNew called before sn_gl_init");
    }

    snError err = sn_gl_meshValidate(params);
    if (err != SN_OK) {
        return err;
    }

    snMemoryAllocator* allocator = sn_gl_getAllocator();
    snGLMesh* newMesh = NULL;
    err = sn_mem_calloc(allocator, (void**)&newMesh, 1, sizeof(snGLMesh));
    if (err != SN_OK) {
        SN_RETURN_ERR(err, "gl: failed to allocate a mesh: %s",
                      sn_err_getLastError());
    }
    newMesh->vertexCount = params->vertexCount;
    newMesh->indexCount = params->indexCount;

    err = sn_gl_meshUpload(newMesh, params);
    if (err != SN_OK) {
        // No half-built mesh: release what was created
        sn_gl_meshReleaseBuffers(sn_vk_dev_getLogicalDevice(), newMesh);
        sn_mem_free(allocator, newMesh);
        return err;
    }

    SN_LOG_DEBUG("gl: created a mesh with %u vertices and %u indices",
                 newMesh->vertexCount, newMesh->indexCount);
    *mesh = newMesh;
    return SN_OK;
}

// ---------------------------------------------------------
void sn_gl_meshDestroy(snGLMesh* mesh) {
    if (mesh == NULL) {
        return;
    }
    SN_ASSERT(sn_gl_isInitialized());

    // A frame in flight may still read the buffers
    VkDevice device = sn_vk_dev_getLogicalDevice();
    vkDeviceWaitIdle(device);

    sn_gl_meshReleaseBuffers(device, mesh);
    sn_mem_free(sn_gl_getAllocator(), mesh);
}
