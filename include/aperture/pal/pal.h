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

/*  pal.h
 *  Platform Abstraction Layer
 */

#ifndef AP_PAL_H
#define AP_PAL_H

// clang-format off
#include "aperture/prereqs.h"

// Core functionality
#include "aperture/pal/pal_core.h"

// Time-related functionality
#include "aperture/pal/pal_time.h"

// Graphics functionality
#include "aperture/pal/pal_gfx.h"

// Job subsystem
#include "aperture/pal/pal_job.h"
#include "aperture/pal/pal_thread.h"

// CPU subsystem
#include "aperture/pal/pal_cpu.h"

// clang-format on
#endif  // AP_PAL_H
