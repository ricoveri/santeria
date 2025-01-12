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
 * pal_vulkan.c
 * ---------------
 * PAL: Vulkan platform abstraction layer
 */

#include <SDL3/SDL_vulkan.h>
#include <vulkan/vulkan.h>

// clang-format off
#include "santeria/pal/pal_core.h"
#include "pal_internal.h"
#include "pal_vulkan.h"
// clang-format on

// ---------------------------------------------------------
snError sn_pal_VkGetRequiredInstanceExt(const char *const **extensions,
                                        snUInt32 *count) {
    SN_ASSERT(sn_pal_wasInit());
    SN_ASSERT(extensions != NULL);
    SN_ASSERT(count != NULL);

    // get the number of required extensions
    const char *const *vk_exts = SDL_Vulkan_GetInstanceExtensions(count);
    if (vk_exts == NULL) {
        SN_RETURN_ERR(SN_ERR_PAL_GFX_GET_VK_INST_EXT,
                      "PAL: failed to get Vulkan instance extensions: %s",
                      SDL_GetError());
    }

    *extensions = vk_exts;

    return SN_OK;
}

// ---------------------------------------------------------
snError sn_pal_VkCreateSurface(snPALGraphicsContext *ctx, VkInstance instance,
                               VkSurfaceKHR *surface) {
    // sanity checks
    SN_ASSERT(sn_pal_wasInit());
    SN_ASSERT(ctx != NULL);

    if (!SDL_Vulkan_CreateSurface(ctx->window, instance, NULL, surface)) {
        SN_RETURN_ERR(SN_ERR_PAL_GFX_CREATE_VK_SURFACE,
                      "PAL: failed to create Vulkan surface: %s",
                      SDL_GetError());
    }
    return SN_OK;
}
