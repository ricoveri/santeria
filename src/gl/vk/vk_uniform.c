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
 * vk_uniform.c
 * ---------------
 * Vulkan: per-frame uniform buffers and their descriptor sets
 */

#include <vulkan/vk_enum_string_helper.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "gl/vk/vk_buffer.h"
#include "gl/vk/vk_uniform.h"
#include "santeria/error.h"
#include "santeria/limits.h"
#include "santeria/log.h"
#include "santeria/memory/memory.h"
#include "santeria/types.h"
// clang-format on

static VkDescriptorSetLayout g_vk_uniform_setLayout = VK_NULL_HANDLE;
static VkDescriptorPool g_vk_uniform_pool = VK_NULL_HANDLE;
static VkDescriptorSet g_vk_uniform_sets[SN_GL_MAX_FRAMES_IN_FLIGHT] = {
    VK_NULL_HANDLE};

// One light UBO per frame in flight. The CPU writes slot N while the GPU may
// still read the other slot, so the two never share a buffer.
static VkBuffer g_vk_uniform_buffers[SN_GL_MAX_FRAMES_IN_FLIGHT] = {
    VK_NULL_HANDLE};
static VkDeviceMemory g_vk_uniform_memory[SN_GL_MAX_FRAMES_IN_FLIGHT] = {
    VK_NULL_HANDLE};
static void* g_vk_uniform_mapped[SN_GL_MAX_FRAMES_IN_FLIGHT] = {NULL};

// ---------------------------------------------------------
snError sn_vk_uniform_init(VkDevice device, VkPhysicalDevice physicalDevice) {
    SN_ASSERT(device != VK_NULL_HANDLE);
    SN_ASSERT(physicalDevice != VK_NULL_HANDLE);
    SN_ASSERT(g_vk_uniform_setLayout == VK_NULL_HANDLE);

    // Set 0 has one binding: the light block, read by the fragment shader
    VkDescriptorSetLayoutBinding binding = {0};
    binding.binding = 0;
    binding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    binding.descriptorCount = 1;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo = {0};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings = &binding;

    VkResult res = vkCreateDescriptorSetLayout(device, &layoutInfo, NULL,
                                               &g_vk_uniform_setLayout);
    if (res != VK_SUCCESS) {
        g_vk_uniform_setLayout = VK_NULL_HANDLE;
        SN_RETURN_ERR(SN_ERR_VK_DESCRIPTOR_CREATE,
                      "vk: failed to create the descriptor set layout: %s",
                      string_VkResult(res));
    }

    // One UBO descriptor per frame in flight
    VkDescriptorPoolSize poolSize = {0};
    poolSize.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    poolSize.descriptorCount = SN_GL_MAX_FRAMES_IN_FLIGHT;

    VkDescriptorPoolCreateInfo poolInfo = {0};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    poolInfo.maxSets = SN_GL_MAX_FRAMES_IN_FLIGHT;

    res = vkCreateDescriptorPool(device, &poolInfo, NULL, &g_vk_uniform_pool);
    if (res != VK_SUCCESS) {
        g_vk_uniform_pool = VK_NULL_HANDLE;
        SN_RETURN_ERR(SN_ERR_VK_DESCRIPTOR_CREATE,
                      "vk: failed to create the descriptor pool: %s",
                      string_VkResult(res));
    }

    // The UBOs: host-visible and coherent, mapped once and kept mapped, so a
    // write is a plain copy. No staging: the frame slot's fence has been
    // waited on before the CPU writes its buffer.
    for (snUInt32 i = 0; i < SN_GL_MAX_FRAMES_IN_FLIGHT; i++) {
        snError err = sn_vk_buffer_create(
            &(snVkBufferCreateParams){
                .device = device,
                .physicalDevice = physicalDevice,
                .size = sizeof(snVkLightUBO),
                .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                .memoryProperties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                    VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            },
            &g_vk_uniform_buffers[i], &g_vk_uniform_memory[i]);
        if (err != SN_OK) {
            return err;
        }
        res = vkMapMemory(device, g_vk_uniform_memory[i], 0,
                          sizeof(snVkLightUBO), 0, &g_vk_uniform_mapped[i]);
        if (res != VK_SUCCESS) {
            g_vk_uniform_mapped[i] = NULL;
            SN_RETURN_ERR(SN_ERR_VK_DESCRIPTOR_CREATE,
                          "vk: failed to map a light UBO: %s",
                          string_VkResult(res));
        }
        // No light until the first sn_vk_uniform_writeLight
        SN_MEM_ZERO(g_vk_uniform_mapped[i], sizeof(snVkLightUBO));
    }

    // One descriptor set per frame slot, all from the same layout
    VkDescriptorSetLayout layouts[SN_GL_MAX_FRAMES_IN_FLIGHT];
    for (snUInt32 i = 0; i < SN_GL_MAX_FRAMES_IN_FLIGHT; i++) {
        layouts[i] = g_vk_uniform_setLayout;
    }
    VkDescriptorSetAllocateInfo allocInfo = {0};
    allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfo.descriptorPool = g_vk_uniform_pool;
    allocInfo.descriptorSetCount = SN_GL_MAX_FRAMES_IN_FLIGHT;
    allocInfo.pSetLayouts = layouts;
    res = vkAllocateDescriptorSets(device, &allocInfo, g_vk_uniform_sets);
    if (res != VK_SUCCESS) {
        SN_RETURN_ERR(SN_ERR_VK_DESCRIPTOR_CREATE,
                      "vk: failed to allocate descriptor sets: %s",
                      string_VkResult(res));
    }

    // Point each set at its UBO. Written once: the buffers never change.
    for (snUInt32 i = 0; i < SN_GL_MAX_FRAMES_IN_FLIGHT; i++) {
        VkDescriptorBufferInfo bufferInfo = {0};
        bufferInfo.buffer = g_vk_uniform_buffers[i];
        bufferInfo.offset = 0;
        bufferInfo.range = sizeof(snVkLightUBO);

        VkWriteDescriptorSet write = {0};
        write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        write.dstSet = g_vk_uniform_sets[i];
        write.dstBinding = 0;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        write.pBufferInfo = &bufferInfo;
        vkUpdateDescriptorSets(device, 1, &write, 0, NULL);
    }

    SN_LOG_DEBUG("vk: uniform buffers and descriptor sets created");
    return SN_OK;
}

// ---------------------------------------------------------
void sn_vk_uniform_shutDown(VkDevice device) {
    if (device != VK_NULL_HANDLE) {
        for (snUInt32 i = 0; i < SN_GL_MAX_FRAMES_IN_FLIGHT; i++) {
            if (g_vk_uniform_mapped[i] != NULL) {
                vkUnmapMemory(device, g_vk_uniform_memory[i]);
            }
            sn_vk_buffer_destroy(device, &g_vk_uniform_buffers[i],
                                 &g_vk_uniform_memory[i]);
        }
        // Destroying the pool frees its sets
        if (g_vk_uniform_pool != VK_NULL_HANDLE) {
            vkDestroyDescriptorPool(device, g_vk_uniform_pool, NULL);
        }
        if (g_vk_uniform_setLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(device, g_vk_uniform_setLayout, NULL);
        }
    }
    for (snUInt32 i = 0; i < SN_GL_MAX_FRAMES_IN_FLIGHT; i++) {
        g_vk_uniform_mapped[i] = NULL;
        g_vk_uniform_sets[i] = VK_NULL_HANDLE;
    }
    g_vk_uniform_pool = VK_NULL_HANDLE;
    g_vk_uniform_setLayout = VK_NULL_HANDLE;
}

// ---------------------------------------------------------
VkDescriptorSetLayout sn_vk_uniform_getSetLayout(void) {
    return g_vk_uniform_setLayout;
}

// ---------------------------------------------------------
VkDescriptorSet sn_vk_uniform_getSet(snUInt32 frame) {
    SN_ASSERT(frame < SN_GL_MAX_FRAMES_IN_FLIGHT);
    return g_vk_uniform_sets[frame];
}

// ---------------------------------------------------------
void sn_vk_uniform_writeLight(snUInt32 frame, const snVkLightUBO* light) {
    SN_ASSERT(frame < SN_GL_MAX_FRAMES_IN_FLIGHT);
    SN_ASSERT(light != NULL);
    SN_ASSERT(g_vk_uniform_mapped[frame] != NULL);
    SN_MEM_COPY(g_vk_uniform_mapped[frame], light, sizeof(*light));
}
