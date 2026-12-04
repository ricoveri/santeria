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
 * math_numbers.h
 * ---------------
 * Mathematics (mostly arithmetic)
 */

#include <stddef.h>

// clang-format off
#include "santeria/math/math_numbers.h"
#include "santeria/types.h"
// clang-format on

// ---------------------------------------------------------
snUInt64 sn_math_getClosestPrime(snUInt64 n) {
    // If the number is negative, return 2 (the first prime number)
    if (n < 0) {
        return 2;
    }

    // If the number is 0 or 1, return 2
    if (n == 0 || n == 1) {
        return 2;
    }

    // If the number is even, add 1 to it to make it odd
    if (n % 2 == 0) {
        n++;
    } else {
        // If the number is odd, start with the next odd number
        n += 2;
    }

    // Loop until a prime number is found
    while (true) {
        // Assume the number is prime
        snBool is_prime = true;

        // Loop through all odd numbers from 3 to the square root of the number
        for (snUInt64 i = 3; i * i <= n; i += 2) {
            // If the number is divisible by i, it is not prime
            if (n % i == 0) {
                is_prime = false;
                break;
            }
        }

        // If the number is prime, return it
        if (is_prime) {
            return n;
        }

        // Increment the number by 2
        n += 2;
    }
}

// ---------------------------------------------------------
snFloat32 sn_math_degToRad(snFloat32 degrees) {
    return degrees * (SN_MATH_PI / 180.0F);
}
