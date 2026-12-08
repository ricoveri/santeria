# Tutorial 3: Transforming meshes

A mesh's vertices never change after `sn_gl_meshNew`. To move, turn or resize it, you give each draw a **model matrix**: `sn_gl_draw(mesh, &model)`. The GPU multiplies every vertex by it. This tutorial shows how to build model matrices, why their order matters, and how to animate them. The examples are `ex_gl_cube` (a fixed tilt), `ex_gl_cube_rotation` (a spin over time) and `ex_gl_cube_scale` (a pulsing size).

Transforms are easiest to see with a camera, so the snippets assume one is set as in `ex_gl_cube` ([tutorial 4](gl-04-camera.md) explains it). All positions are in the right-handed, Y-up world of [tutorial 2](gl-02-coordinates.md).

## The three basic transforms

The math module builds each one into an `snMat4f` (include `santeria/math/math_matrix.h`). Each function **writes** a complete matrix; none modifies an existing one.

**Translation** moves by an offset:

```c
snMat4f translate;
sn_math_mat4fTranslate(&translate, (snVector3f){2.0F, 0.0F, -1.0F});
```

**Rotation** turns about one axis through the origin, by an angle in radians. A positive angle turns counter-clockwise when looking down the axis towards the origin:

```c
snMat4f rotate;
sn_math_mat4fRotateY(&rotate, sn_math_degToRad(30.0F));  // also RotateX, RotateZ
```

**Scale** stretches along each axis, with one factor per axis:

```c
snMat4f scale;
sn_math_mat4Scale(&scale, (snVector3f){2.0F, 0.5F, 1.0F});  // X, Y, Z
SN_MATH_MAT4_SCALE_UNIFORM(&scale, 2.0F);                   // same factor on all three
```

The identity matrix (`sn_math_mat4fIdentity`) is "no transform": the mesh is drawn exactly where its vertices are.

## Combining them: order matters

Combine transforms by multiplying their matrices with `sn_math_mat4fMultiply(&out, &lhs, &rhs)`, which computes `out = lhs * rhs`. When the result is applied to a vertex, **the rightmost matrix acts first**.

The usual recipe is `model = T * R * S`: scale the mesh, rotate it about its own center, then move it into place.

```c
snMat4f model;
sn_math_mat4fMultiply(&model, &rotate, &scale);      // R * S
sn_math_mat4fMultiply(&model, &translate, &model);   // T * (R * S)
```

(`out` may be the same matrix as `lhs` or `rhs`, as in the second line.)

Swapping the order gives a different result, because rotations always turn about the **origin**:

![T * R spins the square in place and then moves it to x = 4; R * T moves it to x = 4 first and then swings it around the origin to about (2.8, 2.8)](img/transform-order.svg)

- `T * R`: rotate first, while the mesh is still centered on the origin, so it spins in place. Then move it.
- `R * T`: move first, then rotate. The rotation now swings the mesh around the world origin, like a ball on a string.

If an object orbits when you wanted it to spin, your order is reversed.

### Rotating about another point

To spin a mesh about a point `p` other than its own origin (a door about its hinge), move `p` to the origin, rotate, and move back: `model = T(p) * R * T(-p)`.

```c
snVector3f hinge = {0.5F, 0.0F, 0.0F};
snMat4f toOrigin, back, turn, model;
sn_math_mat4fTranslate(&toOrigin, (snVector3f){-hinge.x, -hinge.y, -hinge.z});
sn_math_mat4fTranslate(&back, hinge);
sn_math_mat4fRotateY(&turn, sn_math_degToRad(60.0F));
sn_math_mat4fMultiply(&model, &turn, &toOrigin);  // R * T(-p)
sn_math_mat4fMultiply(&model, &back, &model);     // T(p) * R * T(-p)
```

### Several rotations

`ex_gl_cube` tilts its cube so three faces show: `model = Rx(35°) * Ry(45°)`. The Y rotation acts first and turns the cube a quarter of the way round; the X rotation then tips its top towards the camera.

```c
snMat4f rotY, rotX, model;
sn_math_mat4fRotateY(&rotY, sn_math_degToRad(45.0F));
sn_math_mat4fRotateX(&rotX, sn_math_degToRad(35.0F));
sn_math_mat4fMultiply(&model, &rotX, &rotY);
```

![The cube tilt: Ry(45°) seen from above turns +Z and -X towards the camera, then Rx(35°) seen from -X tips +Y towards the camera](../gl/img/model-tilt.svg)

## One mesh, many objects

The transform belongs to the draw, not to the mesh, so one mesh can be drawn any number of times per frame, each time somewhere else:

```c
if (sn_gl_frameBegin() == SN_OK) {
    sn_gl_setViewProjection(&viewProj);
    for (int i = 0; i < 5; i++) {
        snMat4f model;
        sn_math_mat4fTranslate(&model,
                               (snVector3f){(snFloat32)(i - 2) * 1.5F, 0.0F, 0.0F});
        sn_gl_draw(cube, &model);  // five cubes in a row, one mesh
    }
    sn_gl_frameEnd();
}
```

Draw order does not matter when objects overlap: GL keeps a depth buffer, so at each pixel the nearest surface wins. `ex_gl_2cubes` draws one cube behind another, and draws the far one last to show this.

## Animation: transforms over time

To animate, rebuild the model matrix every frame from the elapsed time. Use time, not a frame counter, so the speed does not depend on how fast the machine draws. `ex_gl_cube_rotation` spins its cube clockwise, seen from above, at 3 degrees per second:

```c
#include "santeria/pal/pal_time.h"

snUInt64 startNS = sn_time_getTicksNS();  // before the loop

// every frame:
snFloat32 seconds =
    (snFloat32)((double)(sn_time_getTicksNS() - startNS) / 1e9);
snFloat32 spinDegrees = -3.0F * seconds;  // negative: clockwise from above
sn_math_mat4fRotateY(&rotY, sn_math_degToRad(45.0F + spinDegrees));
sn_math_mat4fMultiply(&model, &rotX, &rotY);
```

The spin goes into the Y rotation, which acts **before** the tilt, so the cube turns about its own vertical axis and keeps its top in view. Putting it after the tilt (`Ry(spin) * Rx * Ry`) would spin the tilted cube about the world's vertical axis instead, which wobbles.

### Scaling over time

Any transform can be animated the same way. `ex_gl_cube_scale` keeps the tilt fixed and grows the cube from 1x to 2x and back, with the factor following a sine wave. A cosine, shifted and scaled to the range, starts at the minimum, peaks at half a period and returns:

```c
// every frame:
snFloat32 phase = 2.0F * SN_MATH_PI * seconds / 4.0F;  // 4 s per cycle
snFloat32 factor = 1.5F - (0.5F * cosf(phase));        // 1x -> 2x -> 1x
SN_MATH_MAT4_SCALE_UNIFORM(&scale, factor);
sn_math_mat4fMultiply(&model, &rot, &scale);           // rot = Rx * Ry, built once
```

The scale is the rightmost matrix, so it acts first: the cube grows about its own center, then is turned and tilted. Scaling last (`S * R`) would stretch along the world axes instead, which only matters for non-uniform factors.

## Things to try

- In `ex_gl_cube`, swap the operands of the final multiply (`Ry * Rx`) and see a different face come forward.
- Make the cube orbit the origin instead of spinning: `model = Ry(angle) * T(2, 0, 0)`.
- Scale the cube to a flat tile (`sn_math_mat4Scale` with `{1.0F, 0.1F, 1.0F}`) and lay several side by side.
- In `ex_gl_cube_scale`, make the scale non-uniform (for example, only Y pulses).

Next: [Tutorial 4: The camera](gl-04-camera.md).
