/*
 * Aperture - A simple game engine in C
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
 * vk.h
 * ---------------
 * Vulkan: Vulkan interface
 */

#ifndef AP_VK_H
#define AP_VK_H

// clang-format off
/* Vulkan headers */
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>
#include <vulkan/vk_enum_string_helper.h>
// clang-format on

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/log.h"
#include "aperture/memory/memory.h"
#include "aperture/types.h"
// clang-format on

// Core Vulkan functions
#include "gl/vk/vk_core.h"

// Layer configuration functions
#include "gl/vk/vk_layers.h"

// Extension configuration functions
#include "gl/vk/vk_extensions.h"

// Physical and logical device configuration and management
#include "gl/vk/vk_devices.h"

// Window surface management
#include "gl/vk/vk_window_surface.h"

// Swap chain management
#include "gl/vk/vk_swapchain.h"

// Graphics pipeline management
#include "gl/vk/vk_pipeline.h"

// Shader management
#include "gl/vk/vk_shader.h"

// Command buffer management
#include "gl/vk/vk_command.h"

// Drawing functions
#include "gl/vk/vk_draw.h"

#endif  // AP_VK_H
