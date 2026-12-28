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
 * pal_job_internal.h
 * ---------------
 * PAL: job internals shared with the worker pool. Not part of the public API.
 */

#ifndef SN_PAL_JOB_INTERNAL_H
#define SN_PAL_JOB_INTERNAL_H

// clang-format off
#include "santeria/prereqs.h"  // IWYU pragma: keep

#include "santeria/pal/pal_job.h"
// clang-format on

/**
 * @brief Runs a dequeued job on the calling thread and destroys it.
 *
 * @param job A job returned by sn_job_dequeue().
 */
void sn_job_execute(snJob* job);

#endif  // SN_PAL_JOB_INTERNAL_H
