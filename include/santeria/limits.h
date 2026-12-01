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
 * limits.h
 * ---------------
 * All limits and constraints are defined here
 */

#ifndef SN_LIMITS_H
#define SN_LIMITS_H

// clang-format off
#include "santeria/prereqs.h"
// clang-format on

// cvar limits
#define SN_CVAR_MAX_NAME_LEN 64  // maximum length of a cvar name
#define SN_CVAR_MAP_SIZE 128     // maximum number of cvars
#define SN_CVAR_MAX_STR_SIZE 64  // maximum length of a cvar string

// job system limits
#define SN_JOB_NAME_MAX_LEN 32  // job name size

// error handling limits
#define SN_ERR_MAX_LEN 512

// thread pool limits
#define SN_THREAD_WORKER_NAME_MAX_LEN 32  // max length of a worker thread name
#define SN_THREAD_MAX_WORKERS 32          // maximum number of worker threads

// input system limits
#define SN_ACTION_INPUT_BINDING_MAX \
    512U                         // maximum number of input bindings per context
#define SN_IN_ACTION_ID_NOOP 0U  // no-op action ID
#define SN_IN_ACTION_ID_MIN 15U  // minimum action ID
#define SN_IN_ACTION_ID_MAX 255U  // maximum action ID

// renderer limits
#define SN_GL_MAX_FRAMES_IN_FLIGHT 2  // maximum number of frames in flight
#define SN_GL_MAX_SWAPCHAIN_IMAGES 8  // maximum number of swapchain images

#endif  // SN_LIMITS_H
