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
 * pal_time.h
 * ---------------
 * PAL: time-related functions
 */

#ifndef SN_PAL_TIME_H
#define SN_PAL_TIME_H

// clang-format off
#include "santeria/prereqs.h"
#include "santeria/types.h"
// clang-format on

/**
 * @brief Retrieves the number of milliseconds since the PAL was initialized.
 *
 * @return The number of milliseconds since the PAL was initialized.
 */
snUInt64 sn_time_getTicks(void);

/**
 * @brief Retrieves the current time in nanoseconds.
 *
 * This function returns the number of ticks in nanoseconds since an unspecified
 * starting point.
 *
 * @return The current time in nanoseconds as an unsigned 64-bit integer.
 */
snUInt64 sn_time_getTicksNS(void);

#endif  // SN_PAL_TIME_H
