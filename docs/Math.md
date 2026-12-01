# Math

Deliberately tiny. The module currently contains scalar helper macros, one number-theory function and two 2D vector types. There are no matrices, quaternions, trigonometry wrappers or SIMD types.

| Header | Source |
|--------|--------|
| `santeria/math/math_numbers.h` | `src/math/math_numbers.c` |
| `santeria/math/math_vector.h` | – (types only) |

## Macros (`math_numbers.h`)

Plain function-like macros. Arguments are evaluated more than once: do not pass expressions with side effects.

| Macro | Expansion |
|-------|-----------|
| `SN_MATH_MIN(x, y)` | `((x) < (y) ? (x) : (y))` |
| `SN_MATH_MAX(x, y)` | `((x) > (y) ? (x) : (y))` |
| `SN_MATH_CLAMP(x, lower, upper)` | `SN_MATH_MAX(lower, SN_MATH_MIN(x, upper))`. If `lower > upper`, `lower` wins. |

## Functions

```c
snUInt64 sn_math_getClosestPrime(snUInt64 n);
```

Returns a prime number at or near `n`, used to size hash tables (the hash map picks its bucket count with it).

Actual algorithm (differs from the header comment "closest"):
1. `n` is 0 or 1 → returns `2`.
2. `n` even → start at `n + 1`; `n` odd → start at `n + 2`.
3. Trial-divide the candidate by odd `i` from 3 while `i * i <= candidate`; if divisible, add 2 and retry.

Consequences:
- The result is always **strictly greater** than `n` when `n >= 2` (`2 → 3`, `3 → 5`, `128 → 131`). It never returns `n` even if `n` is prime, and never returns a smaller prime.
- Complexity is O(√n) per candidate; fine for table sizes, not for very large `n`.
- No overflow check near `UINT64_MAX`.

## Types (`math_vector.h`)

```c
typedef struct { snFloat32 x; snFloat32 y; } snVector2f;
typedef struct { snUInt32  x; snUInt32  y; } snVector2u;
```

No operations are defined on them yet. They are used only as members of `snInputActionState` ([input](pal/input.md)) for the unimplemented axis states.
