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
 * vk_buffer.c
 * ---------------
 * Vulkan: Buffer creation, destruction and upload
 */

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "gl/vk/vk_buffer.h"
#include "santeria/error.h"
#include "santeria/types.h"
// clang-format on

// Finds the first memory type allowed by typeBits that has all the requested
// properties. Returns false when there is none.
// NOLINTBEGIN(bugprone-easily-swappable-parameters)
static snBool sn_vk_buffer_findMemoryType(VkPhysicalDevice physicalDevice,
                                          snUInt32 typeBits,
                                          VkMemoryPropertyFlags properties,
                                          snUInt32* typeIndex) {
    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProps);

    for (snUInt32 i = 0; i < memProps.memoryTypeCount; i++) {
        snBool allowed = (typeBits & (1U << i)) != 0;
        snBool hasProps =
            (memProps.memoryTypes[i].propertyFlags & properties) == properties;
        if (allowed && hasProps) {
            *typeIndex = i;
            return true;
        }
    }
    return false;
}
// NOLINTEND(bugprone-easily-swappable-parameters)

// Allocates memory for an existing buffer and binds it. On failure *memory
// is VK_NULL_HANDLE and the buffer is left untouched.
static snError sn_vk_buffer_allocateMemory(const snVkBufferCreateParams* params,
                                           VkBuffer buffer,
                                           VkDeviceMemory* memory) {
    VkMemoryRequirements memReqs;
    vkGetBufferMemoryRequirements(params->device, buffer, &memReqs);

    snUInt32 typeIndex = 0;
    if (!sn_vk_buffer_findMemoryType(params->physicalDevice,
                                     memReqs.memoryTypeBits,
                                     params->memoryProperties, &typeIndex)) {
        SN_RETURN_ERR(SN_ERR_VK_MEMORY_ALLOC,
                      "vk: no memory type with properties 0x%x for a buffer",
                      (unsigned)params->memoryProperties);
    }

    VkMemoryAllocateInfo allocInfo = {0};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memReqs.size;
    allocInfo.memoryTypeIndex = typeIndex;

    VkResult res = vkAllocateMemory(params->device, &allocInfo, NULL, memory);
    if (res != VK_SUCCESS) {
        *memory = VK_NULL_HANDLE;
        SN_RETURN_ERR(SN_ERR_VK_MEMORY_ALLOC,
                      "vk: failed to allocate %llu bytes of buffer memory: %s",
                      (unsigned long long)memReqs.size, string_VkResult(res));
    }

    res = vkBindBufferMemory(params->device, buffer, *memory, 0);
    if (res != VK_SUCCESS) {
        vkFreeMemory(params->device, *memory, NULL);
        *memory = VK_NULL_HANDLE;
        SN_RETURN_ERR(SN_ERR_VK_MEMORY_ALLOC,
                      "vk: failed to bind buffer memory: %s",
                      string_VkResult(res));
    }
    return SN_OK;
}

// ---------------------------------------------------------
snError sn_vk_buffer_create(const snVkBufferCreateParams* params,
                            VkBuffer* buffer, VkDeviceMemory* memory) {
    SN_ASSERT(params != NULL);
    SN_ASSERT(params->size > 0);
    SN_ASSERT(buffer != NULL && memory != NULL);

    *buffer = VK_NULL_HANDLE;
    *memory = VK_NULL_HANDLE;

    VkBufferCreateInfo bufferInfo = {0};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = params->size;
    bufferInfo.usage = params->usage;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkResult res = vkCreateBuffer(params->device, &bufferInfo, NULL, buffer);
    if (res != VK_SUCCESS) {
        *buffer = VK_NULL_HANDLE;
        SN_RETURN_ERR(SN_ERR_VK_BUFFER_CREATE,
                      "vk: failed to create a buffer of %llu bytes: %s",
                      (unsigned long long)params->size, string_VkResult(res));
    }

    snError err = sn_vk_buffer_allocateMemory(params, *buffer, memory);
    if (err != SN_OK) {
        sn_vk_buffer_destroy(params->device, buffer, memory);
    }
    return err;
}

// ---------------------------------------------------------
void sn_vk_buffer_destroy(VkDevice device, VkBuffer* buffer,
                          VkDeviceMemory* memory) {
    SN_ASSERT(buffer != NULL && memory != NULL);

    if (*buffer != VK_NULL_HANDLE) {
        vkDestroyBuffer(device, *buffer, NULL);
        *buffer = VK_NULL_HANDLE;
    }
    if (*memory != VK_NULL_HANDLE) {
        vkFreeMemory(device, *memory, NULL);
        *memory = VK_NULL_HANDLE;
    }
}

// Records every copy into cmd, from beginning to end
static VkResult sn_vk_buffer_recordCopies(VkCommandBuffer cmd,
                                          const snVkBufferCopyParams* params) {
    VkCommandBufferBeginInfo beginInfo = {0};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    VkResult res = vkBeginCommandBuffer(cmd, &beginInfo);
    if (res != VK_SUCCESS) {
        return res;
    }
    for (snUInt32 i = 0; i < params->copyCount; i++) {
        const snVkBufferCopy* copy = &params->copies[i];
        VkBufferCopy region = {
            .srcOffset = copy->srcOffset,
            .dstOffset = 0,
            .size = copy->size,
        };
        vkCmdCopyBuffer(cmd, params->src, copy->dst, 1, &region);
    }
    return vkEndCommandBuffer(cmd);
}

// Submits cmd and waits for the queue to go idle
static VkResult sn_vk_buffer_submitAndWait(VkQueue queue, VkCommandBuffer cmd) {
    VkSubmitInfo submitInfo = {0};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &cmd;

    VkResult res = vkQueueSubmit(queue, 1, &submitInfo, VK_NULL_HANDLE);
    if (res != VK_SUCCESS) {
        return res;
    }
    return vkQueueWaitIdle(queue);
}

// ---------------------------------------------------------
snError sn_vk_buffer_copy(const snVkBufferCopyParams* params) {
    SN_ASSERT(params != NULL);
    SN_ASSERT(params->copies != NULL && params->copyCount > 0);

    // Allocate a one-shot command buffer
    VkCommandBufferAllocateInfo allocInfo = {0};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = params->commandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VkResult res = vkAllocateCommandBuffers(params->device, &allocInfo, &cmd);
    if (res != VK_SUCCESS) {
        SN_RETURN_ERR(SN_ERR_VK_BUFFER_UPLOAD,
                      "vk: failed to allocate an upload command buffer: %s",
                      string_VkResult(res));
    }

    res = sn_vk_buffer_recordCopies(cmd, params);
    if (res == VK_SUCCESS) {
        res = sn_vk_buffer_submitAndWait(params->queue, cmd);
    }
    vkFreeCommandBuffers(params->device, params->commandPool, 1, &cmd);

    if (res != VK_SUCCESS) {
        SN_RETURN_ERR(SN_ERR_VK_BUFFER_UPLOAD, "vk: buffer upload failed: %s",
                      string_VkResult(res));
    }
    return SN_OK;
}
