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
 * pal_internal.h
 * ---------------
 * PAL: Internal functions
 */

#ifndef AP_PALINTERNAL_H
#define AP_PALINTERNAL_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/collection/collection.h"
#include "aperture/memory/memory.h"

//////////////////////////
// Core subsystem
//////////////////////////

// SDL3
// -----
// see: https://wiki.libsdl.org/SDL3/README
// see: https://wiki.libsdl.org/SDL3/README/migration
APERTURE_CLANG_SUPPRESS_WARNING_WITH_PUSH("-Weverything")
#include <SDL3/SDL.h>
APERTURE_CLANG_SUPPRESS_WARNING_POP

// clang-format on

extern apMemoryAllocator *g_pal_malloc;  // internal memory allocator

//////////////////////////
// Worker thread subsystem
//////////////////////////

// FIXME: doc me
// FIXME: these need to be internal functions
typedef struct apWorkerThread apWorkerThread;

apError ap_thread_init(apUInt8 num_workers, apQueue *job_queue);
apBool ap_thread_isActive(void);
apError ap_thread_start(void);
void ap_thread_waitForWorkers(void);
apError ap_thread_shutDown(void);
void ap_thread_setActive(apBool active);

#endif  // AP_PALINTERNAL_H
