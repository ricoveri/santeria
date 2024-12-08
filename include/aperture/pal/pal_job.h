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
 * pal_job.h
 * ---------------
 * PAL: Job subsystem
 */

#ifndef AP_PAL_JOB_H
#define AP_PAL_JOB_H

// clang-format off
#include "aperture/prereqs.h"
#include "aperture/error.h"
#include "aperture/pal/pal_core.h"
#include "aperture/collection/collection.h"
#include "aperture/memory/memory.h"
#include "aperture/types.h"
#include "aperture/log.h"
// clang-format on

//////////////////////////
// Job subsystem
//////////////////////////
// FIXME: doc me
struct apJobContext;
struct apJob;

// FIXME: doc me
typedef void (*apJobFunc)(struct apJobContext *);

// FIXME: doc me
typedef struct apJob {
    apUInt8 id;
    apJobFunc func;
    void *data;
} apJob;

// FIXME: doc me
typedef struct apJobContext {
    apUInt8 job_id;
    void *data;
} apJobContext;

// FIXME: doc me
apError ap_job_init(apUInt8 num_workers);
apBool ap_job_wasInit(void);
apError ap_job_schedule(apJobFunc func, void *data);
void ap_job_join(void);
void ap_job_stop(void);
apError ap_job_shutDown(void);

#endif  // AP_PAL_JOB_H
