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
 * vk_uniform.h
 * ---------------
 * Vulkan: per-frame uniform buffers and their descriptor sets
 * ---------------
 * Ownership:
 * - The descriptor set layout (set 0), the descriptor pool and one descriptor
 *   set per frame in flight
 * - One persistently mapped light UBO per frame in flight
 */

#ifndef SN_VK_UNIFORM_H
#define SN_VK_UNIFORM_H

#include <stddef.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
#include "santeria/types.h"
// clang-format on

/**
 * @struct snVkLightUBO
 * @brief The light block, set 0 binding 0, as the fragment shader reads it
 * (`layout(std140) uniform Light` in `shader.frag`).
 *
 * std140 puts a vec3 on a 16-byte boundary, and a scalar that follows it fits
 * in the vec3's fourth slot. The fields are laid out so that no padding is
 * needed between a vec3 and the scalar next to it.
 */
typedef struct snVkLightUBO {
    snFloat32 position[3];   // offset 0: world-space position
    snInt32 type;            // offset 12: snGLLightType
    snFloat32 direction[3];  // offset 16: world-space unit cone axis
    snFloat32 range;         // offset 28: distance where light reaches zero
    snFloat32 color[3];      // offset 32: light color
    snFloat32 intensity;     // offset 44: color multiplier
    snFloat32 ambient[3];    // offset 48: ambient term
    snFloat32 pad0;          // offset 60: unused
    snFloat32 cosInner;      // offset 64: cosine of the inner half-angle
    snFloat32 cosOuter;      // offset 68: cosine of the outer half-angle
    snFloat32 pad1[2];       // offset 72: unused (struct size, multiple of 16)
} snVkLightUBO;

SN_STATIC_ASSERT(sizeof(snVkLightUBO) == 80, "snVkLightUBO must be 80 bytes");
SN_STATIC_ASSERT(offsetof(snVkLightUBO, direction) == 16,
                 "std140: direction at 16");
SN_STATIC_ASSERT(offsetof(snVkLightUBO, color) == 32, "std140: color at 32");
SN_STATIC_ASSERT(offsetof(snVkLightUBO, ambient) == 48,
                 "std140: ambient at 48");
SN_STATIC_ASSERT(offsetof(snVkLightUBO, cosInner) == 64,
                 "std140: cosInner at 64");

/**
 * @brief Creates the descriptor set layout, the pool, one light UBO per frame
 * in flight and one descriptor set per UBO.
 *
 * Every UBO starts zeroed (light type 0, no light). Must be called before the
 * graphics pipeline is created, since the pipeline layout needs the set
 * layout.
 *
 * @param device The logical device.
 * @param physicalDevice The physical device (to pick a memory type).
 * @return SN_OK, SN_ERR_VK_DESCRIPTOR_CREATE, SN_ERR_VK_BUFFER_CREATE or
 * SN_ERR_VK_MEMORY_ALLOC. After a failure sn_vk_uniform_shutDown still frees
 * whatever was created.
 */
snError sn_vk_uniform_init(VkDevice device, VkPhysicalDevice physicalDevice);

/**
 * @brief Destroys everything sn_vk_uniform_init created. Safe after a partial
 * init and when called twice. The GPU must be idle.
 *
 * @param device The logical device (may be VK_NULL_HANDLE).
 */
void sn_vk_uniform_shutDown(VkDevice device);

/**
 * @brief Gets the descriptor set layout (set 0).
 *
 * @return The layout, or VK_NULL_HANDLE before sn_vk_uniform_init.
 */
VkDescriptorSetLayout sn_vk_uniform_getSetLayout(void);

/**
 * @brief Gets the descriptor set of a frame slot.
 *
 * @param frame Frame slot, below SN_GL_MAX_FRAMES_IN_FLIGHT.
 * @return The set pointing at that slot's light UBO.
 */
VkDescriptorSet sn_vk_uniform_getSet(snUInt32 frame);

/**
 * @brief Copies the light block into a frame slot's UBO.
 *
 * The memory is host-coherent, so no flush is needed. The slot must not be in
 * use by the GPU: call it only while the frame that owns the slot is open
 * (sn_vk_draw_frameBegin has waited on its fence).
 *
 * @param frame Frame slot, below SN_GL_MAX_FRAMES_IN_FLIGHT.
 * @param light The block to copy.
 */
void sn_vk_uniform_writeLight(snUInt32 frame, const snVkLightUBO* light);

#endif  // SN_VK_UNIFORM_H
