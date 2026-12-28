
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
 * gl_queue.h
 * ---------------
 * Renderer: what the next frame will draw. Not part of the public API.
 */

#ifndef SN_GL_QUEUE_H
#define SN_GL_QUEUE_H

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "gl/vk/vk_uniform.h"
#include "santeria/error.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/math/math_matrix.h"
#include "santeria/types.h"
// clang-format on

/** @brief A queued draw. */
typedef struct snGLQueuedDraw {
    const snGLMesh* mesh;  // borrowed until the frame ends
    snMat4f model;         // model matrix
    snUInt32 view;         // 0: default view, n: views[n - 1]
} snGLQueuedDraw;

/** @brief The queue. Arrays keep their capacity when the queue is reset. */
typedef struct snGLQueue {
    snGLQueuedDraw* draws;
    snUInt32 drawCount;
    snUInt32 drawCapacity;
    snMat4f* views;  // view-projection matrices set for this frame
    snUInt32 viewCount;
    snUInt32 viewCapacity;
    snVkLightUBO light;  // light of the frame
} snGLQueue;

/** @brief Empties the queue and remembers the allocator it grows with. */
void sn_gl_queue_init(snMemoryAllocator* allocator);

/** @brief Empties the queue and frees its arrays. */
void sn_gl_queue_shutDown(void);

/** @brief Drops every draw and goes back to the default view and no light. */
void sn_gl_queue_reset(void);

/**
 * @brief Appends a draw that uses the current view.
 *
 * @return SN_OK, or SN_ERR_MEM_NULL when the queue cannot grow.
 */
snError sn_gl_queue_pushDraw(const snGLMesh* mesh, const snMat4f* model);

/**
 * @brief Sets the view of the draws appended from now on.
 *
 * @return SN_OK, or SN_ERR_MEM_NULL when the queue cannot grow.
 */
snError sn_gl_queue_pushView(const snMat4f* viewProj);

/** @brief Sets the light of the frame. */
void sn_gl_queue_setLight(const snVkLightUBO* light);

/** @brief Read access to the queued data. */
const snGLQueue* sn_gl_queue_get(void);

#endif  // SN_GL_QUEUE_H
