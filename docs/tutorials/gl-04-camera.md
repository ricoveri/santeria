# Tutorial 4: The camera

Tutorials 1 to 3 placed objects. This one decides **where you look from** and **through what lens**. GL has no camera object: a camera is one matrix, the **view-projection** matrix, which you build with the math module and hand to `sn_gl_setViewProjection`. `ex_gl_cube` uses exactly the setup below.

## The two halves

A camera answers two questions, each with its own matrix:

- **View** (`sn_math_mat4fLookAt`): where is the eye and where is it looking? The GPU always draws as if the eye sat at the origin looking down -Z, so the view matrix moves the whole world to put your eye there.
- **Projection** (`sn_math_mat4fPerspective`): what is the lens like? How wide it sees, the shape of the window, and how near and far it can see. It also adds perspective: far things look smaller.

![World space with an eye looking at an object, and view space after the view matrix, where the eye is at the origin and the object lies straight ahead down -Z](../gl/img/world-view.svg)

## Building a camera

```c
#include "santeria/math/math_matrix.h"
#include "santeria/math/math_numbers.h"

snMat4f view, proj, viewProj;

// View: the eye at (0, 0, 3), looking at the origin, with +Y as up
sn_math_mat4fLookAt(&view,
                    (snVector3f){0.0F, 0.0F, 3.0F},   // eye
                    (snVector3f){0.0F, 0.0F, 0.0F},   // center: what it looks at
                    (snVector3f){0.0F, 1.0F, 0.0F});  // worldUp

// Projection: 60 degree vertical field of view, 800x600 window,
// sees from 0.1 to 100 units away
sn_math_mat4fPerspective(&proj, sn_math_degToRad(60.0F), 800.0F / 600.0F,
                         0.1F, 100.0F);

// Combine them: always view first, projection second
sn_math_mat4fViewProjection(&viewProj, &view, &proj);
```

Then set it once per frame, before the draws that should use it:

```c
if (sn_gl_frameBegin() == SN_OK) {
    sn_gl_setViewProjection(&viewProj);
    sn_gl_draw(cube, &model);
    sn_gl_frameEnd();
}
```

`sn_gl_setViewProjection` only works between `sn_gl_frameBegin` and `sn_gl_frameEnd` (`SN_ERR_GL_FRAME_NOT_STARTED` otherwise), and every `sn_gl_frameBegin` resets the camera to the default view (no perspective, the box from -1 to 1). So set it in every frame, even if it did not change. Building the matrix is the costly part, and you only need to redo that when the camera moves.

Use `sn_math_mat4fViewProjection` rather than multiplying by hand: the product must be `projection * view`, and the reversed one compiles, runs and draws garbage.

## The view: `lookAt`

| Parameter | Meaning |
|-----------|---------|
| `eye` | where the camera is, in world space |
| `center` | the point it looks at, in world space. Only the direction from `eye` to `center` matters, not the distance |
| `worldUp` | which way is up. Usually `(0, 1, 0)`. Tilting it rolls the camera. It must not point the same way as the view direction: a camera looking straight down cannot use `(0, 1, 0)` as up; use `(0, 0, -1)` instead |

### Moving the camera: an orbit

To circle around an object, move the eye along a circle and keep looking at the object. Rebuild the view (and the view-projection) each frame:

![Orbit camera seen from above: the eye moves on a circle of radius r around the target, at height h; at angle 0 it sits at (0, h, r), at angle a at (r sin a, h, r cos a)](img/orbit-camera.svg)

```c
#include <math.h>

#include "santeria/pal/pal_time.h"

// before the loop
snUInt64 startNS = sn_time_getTicksNS();
const snFloat32 radius = 3.0F;
const snFloat32 height = 1.5F;

// every frame
snFloat32 seconds = (snFloat32)((double)(sn_time_getTicksNS() - startNS) / 1e9);
snFloat32 angle = sn_math_degToRad(20.0F * seconds);  // 20 degrees per second
snVector3f eye = {radius * sinf(angle), height, radius * cosf(angle)};
sn_math_mat4fLookAt(&view, eye, (snVector3f){0.0F, 0.0F, 0.0F},
                    (snVector3f){0.0F, 1.0F, 0.0F});
sn_math_mat4fViewProjection(&viewProj, &view, &proj);  // proj did not change
```

A growing angle moves the eye counter-clockwise seen from above, so the scene seems to turn clockwise.

Orbiting the camera and spinning the object (tutorial 3) look alike on screen with a single object. With several objects the difference shows: the camera moves the whole view, a model matrix moves one object.

## The projection: the lens

![Side view of the frustum: the eye, the vertical field of view, the near plane at depth 0 and the far plane at depth 1](../gl/img/frustum.svg)

The camera sees a pyramid with its tip cut off, the **frustum**. Anything outside it is not drawn.

| Parameter | Effect | Typical |
|-----------|--------|---------|
| `fovY` | Vertical field of view, in **radians**. Smaller zooms in (a telephoto lens), larger shows more and distorts the edges | 45° to 75°, through `sn_math_degToRad` |
| `aspect` | Window width divided by height. If it does not match the window, everything is stretched | `800.0F / 600.0F` |
| `zNear` | Nearest visible distance; closer things are cut away. Must be greater than 0 | `0.1F` |
| `zFar` | Farthest visible distance | `100.0F` |

**Zoom** by changing `fovY` and rebuilding `proj`. **Moving closer** (a dolly) changes `eye` instead. The two look different: zoom flattens depth, moving closer exaggerates it.

Do not make `zNear` tiny (like 0.0001) just to avoid clipping: once a depth buffer arrives, depth precision is spread between near and far, mostly near the near plane, and distant surfaces would start to flicker against each other.

**Without perspective.** `sn_math_mat4fOrthographic(&proj, left, right, bottom, top, zNear, zFar)` sees a box instead of a pyramid: far things keep their size. It suits 2D scenes, overlays and technical views. GL's default view is this projection with every bound at ±1. Set `right - left` over `top - bottom` to the window's aspect ratio to avoid stretching, for example `(-4, 4, -3, 3, ...)` for 800×600.

The window is fixed at 800×600 today, so `aspect` can be a constant. If the window could be resized, `aspect` would have to follow it; GL does not yet tell you the window size.

## Several cameras in one frame

The camera stays in effect until you set another, so you can switch between draws, for example to draw the scene and then a flat overlay in the default view:

```c
snMat4f defaultView;
sn_math_mat4fOrthographic(&defaultView, -1.0F, 1.0F, -1.0F, 1.0F, -1.0F,
                          1.0F);

if (sn_gl_frameBegin() == SN_OK) {
    sn_gl_setViewProjection(&viewProj);     // 3D camera
    sn_gl_draw(cube, &cubeModel);

    sn_gl_setViewProjection(&defaultView);  // back to the default view
    sn_gl_draw(marker, &markerModel);
    sn_gl_frameEnd();
}
```

Both draws share the whole window: there is no per-camera viewport yet, so true split screen is not possible.

## When the picture is wrong

| Symptom | Check |
|---------|-------|
| Nothing visible | Is the object in front of the eye, and between `zNear` and `zFar`? Is `center` actually where the object is? Did you set the camera inside the frame? |
| Upside down or mirrored | Did you build the projection with `sn_math_mat4fPerspective` (and not an OpenGL-style matrix from elsewhere)? |
| Squashed or stretched | `aspect` does not match the window |
| Everything tiny or huge | `fovY` passed in degrees instead of radians, or the eye too far or too close |
| Garbage or nothing at all | `view` and `proj` multiplied in the wrong order: use `sn_math_mat4fViewProjection` |

That covers the GL API as it stands. The [GL transforms](../gl/transforms.md) reference page goes through the same pipeline in more detail.
