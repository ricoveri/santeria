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
 * vk_buffer.h
 * ---------------
 * Vulkan: Buffer creation, destruction and upload
 * ---------------
 * Ownership:
 * - None. Stateless helpers: buffers and their memory belong to the caller.
 */

#ifndef SN_VK_BUFFER_H
#define SN_VK_BUFFER_H

#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "santeria/error.h"
#include "santeria/types.h"
// clang-format on

/**
 * @struct snVkBufferCreateParams
 * @brief Parameters for sn_vk_buffer_create.
 */
typedef struct snVkBufferCreateParams {
    VkDevice device;                  // logical device
    VkPhysicalDevice physicalDevice;  // used to pick a memory type
    VkDeviceSize size;                // buffer size in bytes (> 0)
    VkBufferUsageFlags usage;         // e.g. VERTEX_BUFFER | TRANSFER_DST
    VkMemoryPropertyFlags memoryProperties;  // e.g. DEVICE_LOCAL
} snVkBufferCreateParams;

/**
 * @struct snVkBufferCopy
 * @brief One copy from the source buffer into a destination buffer.
 */
typedef struct snVkBufferCopy {
    VkBuffer dst;            // destination buffer
    VkDeviceSize srcOffset;  // offset in the source buffer, in bytes
    VkDeviceSize size;       // bytes to copy (written at offset 0 of dst)
} snVkBufferCopy;

/**
 * @struct snVkBufferCopyParams
 * @brief Parameters for sn_vk_buffer_copy.
 */
typedef struct snVkBufferCopyParams {
    VkDevice device;               // logical device
    VkCommandPool commandPool;     // pool for the one-shot command buffer
    VkQueue queue;                 // queue that runs the copy (graphics)
    VkBuffer src;                  // source buffer (TRANSFER_SRC)
    const snVkBufferCopy* copies;  // copies to record
    snUInt32 copyCount;            // number of entries in copies (> 0)
} snVkBufferCopyParams;

/**
 * @brief Creates a buffer and binds freshly allocated memory to it.
 *
 * The memory type is the first one allowed by the buffer's requirements that
 * has all of `memoryProperties`. On failure nothing is left allocated and the
 * output handles are `VK_NULL_HANDLE`.
 *
 * @param params The creation parameters.
 * @param buffer Receives the buffer.
 * @param memory Receives the memory bound to the buffer.
 * @return SN_OK, SN_ERR_VK_BUFFER_CREATE or SN_ERR_VK_MEMORY_ALLOC.
 */
snError sn_vk_buffer_create(const snVkBufferCreateParams* params,
                            VkBuffer* buffer, VkDeviceMemory* memory);

/**
 * @brief Destroys a buffer and frees its memory.
 *
 * Either handle may be `VK_NULL_HANDLE`. Both are reset to `VK_NULL_HANDLE`.
 * The buffer must no longer be in use by the GPU.
 *
 * @param device The logical device.
 * @param buffer The buffer to destroy.
 * @param memory The memory to free.
 */
void sn_vk_buffer_destroy(VkDevice device, VkBuffer* buffer,
                          VkDeviceMemory* memory);

/**
 * @brief Copies regions of a source buffer into destination buffers.
 *
 * Records every copy into one one-shot command buffer, submits it to
 * `queue` and waits for the queue to go idle. Blocking: meant for load-time
 * uploads, not per-frame work. Not thread-safe: the command pool must only
 * be used from one thread.
 *
 * @param params The copy parameters.
 * @return SN_OK or SN_ERR_VK_BUFFER_UPLOAD.
 */
snError sn_vk_buffer_copy(const snVkBufferCopyParams* params);

#endif  // SN_VK_BUFFER_H
