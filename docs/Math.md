# Math

Small and written in-house. The module contains scalar helper macros, angle conversion, one number-theory function, 2D and 3D vector types, an RGB color type and a 4x4 matrix with the transforms a 3D camera needs. There are no quaternions, no matrix inverse and no SIMD.

| Header | Source |
|--------|--------|
| `santeria/math/math_numbers.h` | `src/math/math_numbers.c` |
| `santeria/math/math_vector.h` | `src/math/math_vector.c` |
| `santeria/math/math_color.h` | – (types only) |
| `santeria/math/math_matrix.h` | `src/math/math_matrix.c` |

Trigonometry and square roots come from the C math library (`<math.h>`: `sinf`, `cosf`, `tanf`, `sqrtf`). On Linux, `cmake/deps.cmake` links `m`; on Windows it is part of the C runtime.

## Conventions

- All vector, color and matrix components are `snFloat32`, matching GLSL's 32-bit `vec3` and `mat4`.
- Matrices are **column-major**: element (row `r`, column `c`) is `m[c * 4 + r]`. This is the layout GLSL's `mat4` expects, so an `snMat4f` can be copied to the GPU as is.
- **Column vectors**: a point is transformed as `M * v`. In `M = T * R * S`, scale applies first and translation last.
- **Right-handed** world. Positive rotation angles turn counter-clockwise when looking down the axis towards the origin. Cameras look down -Z.
- Projection targets **Vulkan clip space**: depth 0..1, and Y pointing down. See [GL transforms](gl/transforms.md) for every coordinate space and how to build model, view and projection matrices.
- Angles are in **radians**. Use `sn_math_degToRad` to convert.
- Matrix results come back through an out-param first (`snMat4f *out`) and functions return `void`: none can fail. Vectors are small (12 bytes) and are passed and returned by value.

## Macros (`math_numbers.h`)

Plain function-like macros. Arguments are evaluated more than once: do not pass expressions with side effects.

| Macro | Expansion |
|-------|-----------|
| `SN_MATH_MIN(x, y)` | `((x) < (y) ? (x) : (y))` |
| `SN_MATH_MAX(x, y)` | `((x) > (y) ? (x) : (y))` |
| `SN_MATH_CLAMP(x, lower, upper)` | `SN_MATH_MAX(lower, SN_MATH_MIN(x, upper))`. If `lower > upper`, `lower` wins. |
| `SN_MATH_PI` | `3.14159265358979323846f`. Defined because `M_PI` is not standard C17. |

## Functions (`math_numbers.h`)

```c
snFloat32 sn_math_degToRad(snFloat32 degrees);
```

Returns `degrees * (SN_MATH_PI / 180)`.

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

## Vectors (`math_vector.h`)

```c
typedef struct { snFloat32 x; snFloat32 y; } snVector2f;
typedef struct { snUInt32  x; snUInt32  y; } snVector2u;
typedef struct { snFloat32 x; snFloat32 y; snFloat32 z; } snVector3f;
```

The 2D types have no operations. They are used only as members of `snInputActionState` ([input](pal/input.md)) for the unimplemented axis states.

`snVector3f` is exactly 12 bytes with no padding (checked by `SN_STATIC_ASSERT`), so it can sit directly in a GPU vertex layout.

| Function | Result |
|----------|--------|
| `snVector3f sn_math_vector3fSub(snVector3f lhs, snVector3f rhs)` | `lhs - rhs` |
| `snFloat32 sn_math_vector3fDot(snVector3f lhs, snVector3f rhs)` | `lhs . rhs` |
| `snVector3f sn_math_vector3fCross(snVector3f lhs, snVector3f rhs)` | `lhs x rhs`, right-handed: x cross y = z |
| `snVector3f sn_math_vector3fNormalize(snVector3f vec)` | `vec / length(vec)`. A zero vector is returned unchanged, so the result never contains NaN. |

## Color (`math_color.h`)

```c
typedef struct { snFloat32 r; snFloat32 g; snFloat32 b; } snColor3f;
```

A separate type from `snVector3f` so its fields read as color channels. Also exactly 12 bytes with no padding. No operations are defined.

## Matrices (`math_matrix.h`)

```c
typedef struct snMat4f { snFloat32 m[16]; } snMat4f;  // column-major, 64 bytes
```

| Function | Writes |
|----------|--------|
| `void sn_math_mat4fIdentity(snMat4f *out)` | The identity matrix. |
| `void sn_math_mat4fMultiply(snMat4f *out, const snMat4f *lhs, const snMat4f *rhs)` | `lhs * rhs`: applied to a vector, `rhs` acts first. `out` may alias `lhs` or `rhs` (the product is computed into a local first). |
| `void sn_math_mat4fViewProjection(snMat4f *out, const snMat4f *view, const snMat4f *proj)` | `proj * view`: applied to a vector, `view` acts first. A named `Multiply` whose parameter order fixes the one product that is easy to swap. `out` may alias `view` or `proj`. Use it to build the matrix for `sn_gl_setViewProjection`. |
| `void sn_math_mat4fTranslate(snMat4f *out, snVector3f offset)` | A translation: identity with `m[12..14] = offset`. |
| `void sn_math_mat4fRotateX/Y/Z(snMat4f *out, snFloat32 radians)` | A rotation about one axis. |
| `void sn_math_mat4Scale(snMat4f *out, snVector3f scale)` | A scale: identity with `m[0]`, `m[5]`, `m[10]` set to the factors on X, Y and Z. |
| `SN_MATH_MAT4_SCALE_UNIFORM(out, factor)` | Macro: `sn_math_mat4Scale` with the same factor on all three axes. |
| `void sn_math_mat4fPerspective(snMat4f *out, snFloat32 fovY, snFloat32 aspect, snFloat32 zNear, snFloat32 zFar)` | A Vulkan perspective projection. |
| `void sn_math_mat4fOrthographic(snMat4f *out, snFloat32 left, snFloat32 right, snFloat32 bottom, snFloat32 top, snFloat32 zNear, snFloat32 zFar)` | A Vulkan orthographic projection (no perspective). GL's default view is `(-1, 1, -1, 1, -1, 1)`. |
| `void sn_math_mat4fLookAt(snMat4f *out, snVector3f eye, snVector3f center, snVector3f worldUp)` | A right-handed view matrix. |

Every function except `Multiply` and `ViewProjection` **builds** a complete matrix into `out`; none multiplies into an existing one. Compose with `sn_math_mat4fMultiply`. For example, a model matrix tilted about Y and then X: `model = Rx * Ry`.

### Rotation

With `c = cosf(a)` and `s = sinf(a)`, the non-identity entries are:

| Axis | Entries |
|------|---------|
| X | `m[5] = c`, `m[6] = s`, `m[9] = -s`, `m[10] = c` |
| Y | `m[0] = c`, `m[2] = -s`, `m[8] = s`, `m[10] = c` |
| Z | `m[0] = c`, `m[1] = s`, `m[4] = -s`, `m[5] = c` |

A 90° turn maps x to y about Z, y to z about X, and z to x about Y.

### Scale

`sn_math_mat4Scale(&out, (snVector3f){sx, sy, sz})` writes the identity with `m[0] = sx`, `m[5] = sy` and `m[10] = sz`. Scale lives entirely in the model matrix; GL does nothing extra for it. It scales about the **origin of the space the matrix is applied in**, so scale first (rightmost in `T * R * S`) to grow an object about its own center, before it is turned and moved.

```c
snMat4f scale;
SN_MATH_MAT4_SCALE_UNIFORM(&scale, 2.0F);                       // twice as big
sn_math_mat4Scale(&scale, (snVector3f){1.0F, 0.1F, 1.0F});      // a flat tile
```

Notes:
- A factor of 0 on an axis flattens the object to a plane and makes the matrix singular (not invertible). A negative factor mirrors the object along that axis and flips the winding of its triangles, so back-face culling hides the wrong side.
- The macro evaluates `factor` three times: pass a variable or constant, not an expression with side effects.
- Non-uniform scale (different factors per axis) bends normals if they are multiplied by the model matrix. Lighting needs the inverse transpose of the model's upper 3x3 instead (the *normal matrix*). Uniform scale and plain `T * R * S` models are fine for position-only work.

`ex_gl_cube_scale` animates a uniform scale: the factor follows a cosine of elapsed time between 1x and 2x.

### Perspective

With `f = 1 / tanf(fovY / 2)`, every entry is 0 except:

| Entry | Value | Why |
|-------|-------|-----|
| `m[0]` | `f / aspect` | |
| `m[5]` | `-f` | Vulkan clip space Y points down; this keeps view-space +Y up on screen. |
| `m[10]` | `zFar / (zNear - zFar)` | Depth range 0..1. |
| `m[11]` | `-1` | `w = -z`: the camera looks down -Z. |
| `m[14]` | `zNear * zFar / (zNear - zFar)` | |

A point at `z = -zNear` gets depth 0 and a point at `z = -zFar` gets depth 1.

The Y flip compensates for Vulkan's Y-down clip space: world +Y ends up at the top of the screen and +X on the right, so the image is **not** mirrored. A triangle wound counter-clockwise as seen from the camera stays counter-clockwise on screen. That is why the pipeline uses `VK_FRONT_FACE_COUNTER_CLOCKWISE`, the [mesh winding convention](gl/mesh.md#indices). (A projection without the flip would draw the image upside down, and that mirror is what reverses winding.) `test_math_windingThroughCamera` in `test/t_math.c` pins this.

### Orthographic

Every entry is 0 except:

| Entry | Value | Why |
|-------|-------|-----|
| `m[0]` | `2 / (right - left)` | |
| `m[5]` | `-2 / (top - bottom)` | The same Y flip as the perspective. |
| `m[10]` | `-1 / (zFar - zNear)` | Depth range 0..1, camera looking down -Z. |
| `m[12]` | `-(right + left) / (right - left)` | |
| `m[13]` | `(top + bottom) / (top - bottom)` | |
| `m[14]` | `-zNear / (zFar - zNear)` | |
| `m[15]` | `1` | `w = 1`: no perspective. |

A point at `z = -zNear` gets depth 0 and a point at `z = -zFar` gets depth 1. `zNear` and `zFar` may be negative. With the Y flip, winding behaves as with the perspective: `test_math_windingDefaultView` pins it for GL's default view.

### LookAt

`f = normalize(center - eye)`, `s = normalize(cross(f, worldUp))`, `u = cross(s, f)`. Rows 0, 1 and 2 of the rotation part are `s`, `u` and `-f`; the translation column is `(-dot(s, eye), -dot(u, eye), dot(f, eye))`. `worldUp` must not be parallel to `center - eye`, otherwise `s` is zero and the matrix is degenerate.
