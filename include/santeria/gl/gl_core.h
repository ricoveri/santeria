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
 * gl_core.h
 * ---------------
 * Graphics renderer (core functions)
 */

#ifndef SN_GL_CORE_H
#define SN_GL_CORE_H

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/error.h"
#include "santeria/gl/gl_light.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/math/math_matrix.h"
// clang-format on

/**
 * @struct snGLInitParams
 * @brief Structure to hold initialization parameters for the renderer.
 *
 * This structure contains parameters required for initializing the renderer.
 *
 * @var snGLInitParams::allocator
 * Pointer to a memory allocator used for managing memory allocations.
 */
typedef struct snGLInitParams {
    snMemoryAllocator* allocator;
} snGLInitParams;

/**
 * @brief Initializes the renderer.
 *
 * This function sets up the the renderer using the provided
 * initialization parameters. It must be called before any other the renderer
 * functions are used.
 *
 * @param params A pointer to an snGLInitParams structure containing the
 *               initialization parameters.
 * @return An snError code indicating the success or failure of the
 *         initialization process.
 */
snError sn_gl_init(snGLInitParams* params);

/**
 * @brief Shuts down the the renderer and releases any associated
 * resources.
 *
 * This function should be called when the application is closing or when
 * the renderer is no longer needed. It ensures that all resources
 * allocated by the the renderer are properly released.
 */
void sn_gl_shutDown(void);

/**
 * @brief Begins a frame.
 *
 * Waits for the frame slot to be free, acquires a swapchain image, begins the
 * command buffer and the render pass, binds the pipeline and sets the
 * viewport and scissor, and resets the view-projection to the default view
 * (see sn_gl_setViewProjection). Draw with sn_gl_draw, then close the frame
 * with sn_gl_frameEnd.
 *
 * Three results mean "skip this frame" (no draws, no sn_gl_frameEnd):
 * SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED after a resize,
 * SN_ERR_VK_DRAW_WINDOW_MINIMIZED while the window is minimized, and
 * SN_ERR_VK_DRAW_FRAME on a real failure.
 *
 * @return SN_OK when a frame is open; SN_ERR_GL_NOT_INITIALIZED before
 * sn_gl_init; SN_ERR_GL_FRAME_ALREADY_STARTED if a frame is already open;
 * otherwise one of the skip codes above.
 */
snError sn_gl_frameBegin(void);

/**
 * @brief Draws a mesh with a model matrix.
 *
 * Records the draw immediately: the model matrix goes to the vertex shader
 * as a push constant, then the mesh's buffers are bound and drawn. Draws
 * execute in call order. Valid only between sn_gl_frameBegin and
 * sn_gl_frameEnd.
 *
 * @param mesh The mesh to draw.
 * @param model The model matrix (model space to world space).
 * @return SN_OK on success; SN_ERR_GL_FRAME_NOT_STARTED outside a frame;
 * SN_ERR_GL_MESH_INVALID if mesh or model is NULL.
 */
snError sn_gl_draw(const snGLMesh* mesh, const snMat4f* model);

/**
 * @brief Sets the view-projection matrix for the following draws.
 *
 * The matrix stays in effect for every later sn_gl_draw in the frame until it
 * is set again, so the camera can change between draws (an overlay, for
 * example). Valid only between sn_gl_frameBegin and sn_gl_frameEnd.
 *
 * Every sn_gl_frameBegin resets it to the default view,
 * `sn_math_mat4fOrthographic(m, -1, 1, -1, 1, -1, 1)`: a camera without
 * perspective that sees the box from -1 to 1 on every axis, stretched to
 * the window. It uses the same axes as any camera: +X right, +Y up, +Z
 * towards the viewer.
 *
 * @note The matrix must be `proj * view` (view acts first). Build it with
 * sn_math_mat4fViewProjection, which fixes the order.
 *
 * @param viewProj The view-projection matrix (world space to clip space).
 * @return SN_OK on success; SN_ERR_GL_FRAME_NOT_STARTED outside a frame;
 * SN_ERR_GL_INVALID_ARGUMENT if viewProj is NULL.
 */
snError sn_gl_setViewProjection(const snMat4f* viewProj);

/**
 * @brief Sets the light for the frame.
 *
 * Valid only between sn_gl_frameBegin and sn_gl_frameEnd. Unlike the camera
 * (sn_gl_setViewProjection), the light is not recorded per draw: it goes to a
 * uniform buffer the GPU reads when the frame runs. So the **last call in a
 * frame applies to every draw of that frame**, including draws made before
 * it. Call it once, before the draws.
 *
 * Every sn_gl_frameBegin resets to no light: surfaces show their vertex color
 * unchanged. Direction is normalized by GL, and the cone angles are converted
 * to cosines on the CPU.
 *
 * Lighting needs the mesh normals (`snGLVertex.normal`, unit length, model
 * space). GL transforms them with the inverse transpose of the model matrix,
 * so non-uniform scale is safe.
 *
 * @param light The light (see snGLLight).
 * @return SN_OK on success; SN_ERR_GL_FRAME_NOT_STARTED outside a frame;
 * SN_ERR_GL_INVALID_ARGUMENT if light is NULL, its type is not
 * SN_GL_LIGHT_SPOT, direction has zero length, range is not above 0,
 * intensity is negative, or the cone angles do not satisfy
 * 0 <= innerCone <= outerCone < pi / 2.
 */
snError sn_gl_setLight(const snGLLight* light);

/**
 * @brief Ends a frame: ends the render pass and the command buffer, submits
 * and presents.
 *
 * The frame is closed even when this fails.
 *
 * @return SN_OK on success; SN_ERR_GL_FRAME_NOT_STARTED without a successful
 * sn_gl_frameBegin; SN_ERR_VK_COMMAND_BUFFER_REC_END or SN_ERR_VK_DRAW_FRAME
 * on failure.
 */
snError sn_gl_frameEnd(void);

#endif  // SN_GL_CORE_H
