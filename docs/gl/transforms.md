# Coordinate systems and transforms

How a vertex travels from a mesh to a pixel, which coordinate system each step uses, and how to build the model, view and projection matrices. The matrices come from the [Math](../Math.md) module; GL only pushes them to the GPU.

## The chain of spaces

```mermaid
flowchart LR
    M["model space<br/>(mesh vertices)"] -- "model<br/>sn_gl_draw" --> W[world space]
    W -- "view<br/>sn_math_mat4fLookAt" --> V[view space]
    V -- "projection<br/>sn_math_mat4fPerspective" --> C["clip space<br/>(vec4)"]
    C -- "÷ w<br/>GPU, fixed" --> N[NDC]
    N -- "viewport<br/>GPU, fixed" --> P[pixels]
```

Who does what:

| Step | Done by | When |
|------|---------|------|
| Build `model` | you (CPU), `sn_math_*` | per object, whenever it moves |
| Build `viewProj = proj * view` | you (CPU), `sn_math_mat4fLookAt`, `sn_math_mat4fPerspective`, `sn_math_mat4fViewProjection` | per camera, whenever it moves or the window aspect changes |
| Push `model` | `sn_gl_draw` (offset 0 of the push constant block) | per draw |
| Push `viewProj` | `sn_gl_setViewProjection` (offset 64); `sn_gl_frameBegin` pushes the default view | per camera, inside a frame |
| `clip = viewProj * model * position` | GPU, `shader.vert` | per vertex |
| `ndc = clip.xyz / clip.w` | GPU, fixed hardware (perspective divide) | per vertex |
| NDC to pixels | GPU, fixed hardware (viewport = swapchain extent) | per vertex |

GL converts nothing itself: `sn_gl_setViewProjection` and `sn_gl_draw` copy the 64-byte matrices as they are. All knowledge of axes lives in the matrices you build. A matrix built with another convention (an OpenGL-style projection, for example) is pushed just the same and gives a wrong picture.

## The spaces

| Space | Axes | Units / range | Produced by |
|-------|------|---------------|-------------|
| **Model** | right-handed, Y up; whatever the mesh author chose as origin | any | the mesh data (`snGLVertex.position`) |
| **World** | right-handed, Y up, shared by every object | any | `model * position` |
| **View** | right-handed: +X right, +Y up, **+Z towards the viewer**; the camera sits at the origin looking down **-Z** | any | `view * world` |
| **Clip** | 4D (`x, y, z, w`); `w` holds the distance in front of the camera | visible when `-w ≤ x, y ≤ w` and `0 ≤ z ≤ w` | `proj * view` (written to `gl_Position`) |
| **NDC** | +X right, **+Y down**, **+Z into the screen** | x, y in -1..1; z (depth) in 0..1 | GPU divide by `w` |
| **Framebuffer** | pixels; origin top-left, +Y down | 0..width, 0..height | GPU viewport |

### View space vs. Vulkan NDC

The two systems the projection matrix bridges, as seen by someone looking at the screen:

![View space axes (+X right, +Y up, +Z towards the viewer) next to Vulkan NDC (+X right, +Y down, +Z into the screen)](img/axes.svg)

`sn_math_mat4fPerspective` does the conversion:

- **Y**: its `-f` term flips Y, so view-space up ends up at the top of the screen even though NDC Y points down.
- **Z**: its `w = -z` term stores the distance in front of the camera (view-space -Z) in `w`, and its depth row maps the near plane to depth 0 and the far plane to depth 1, into the screen.

Because the Y flip cancels Vulkan's Y-down axis, the image is **not mirrored**: world +X still appears on the right when the camera looks down world -Z, and triangle winding seen from the camera is the winding on screen (see [Winding](#winding)).

## Model matrix: placing an object in the world

The model matrix maps the mesh's own coordinates to world space. Each draw passes its own (`sn_gl_draw(mesh, &model)`), so one mesh can be drawn many times at different places.

Compose it from translation, rotation and scale. Points are column vectors (`M * v`), so the rightmost matrix acts first:

```c
// model = T * R * S: scale first, then rotate, then move into place
snMat4f translate, rotate, scale, model;
sn_math_mat4fTranslate(&translate, (snVector3f){2.0F, 0.0F, -1.0F});
sn_math_mat4fRotateY(&rotate, sn_math_degToRad(30.0F));
sn_math_mat4Scale(&scale, (snVector3f){1.0F, 1.0F, 1.0F});
sn_math_mat4fMultiply(&model, &rotate, &scale);
sn_math_mat4fMultiply(&model, &translate, &model);
```

Rotations are right-handed: a positive angle turns counter-clockwise when looking down the axis towards the origin. `ex_gl_cube` tilts its cube with `model = Rx(35°) * Ry(45°)`: first 45° about Y, which turns +Z towards +X and +X towards -Z, so the +Z and -X faces end up facing the camera; then 35° about X, which tips +Y towards the camera. Three faces are visible: +Z, -X and +Y.

![The cube tilt: Ry(45°) seen from above turns +Z and -X towards the camera, then Rx(35°) seen from -X tips +Y towards the camera](img/model-tilt.svg)

## View matrix: where the camera is

There is no camera on the GPU: it always draws as if the eye sat at the origin looking down -Z. A camera is a pose in the world, `C`, and the view matrix is its inverse, `V = C⁻¹`: it moves the whole world so that the camera's position lands on the origin and its forward direction on -Z.

![World space with an eye looking at an object, and view space after V where the eye is at the origin and the object lies straight ahead down -Z](img/world-view.svg)

Build it with `sn_math_mat4fLookAt(&view, eye, center, worldUp)`:

| Parameter | Meaning | Typical value |
|-----------|---------|---------------|
| `eye` | camera position, in world space | `{0, 0, 3}` |
| `center` | the point it looks at, in world space | `{0, 0, 0}` |
| `worldUp` | which way is up; fixes the camera's roll. Must not be parallel to `center - eye` | `{0, 1, 0}` |

After the view matrix, a point straight ahead at distance `d` sits at `(0, 0, -d)`.

## Projection matrix: the lens

The projection keeps a truncated pyramid in front of the camera (the **frustum**) and squeezes it into clip space; anything outside is clipped. Build it with `sn_math_mat4fPerspective(&proj, fovY, aspect, zNear, zFar)`:

![Side view of the frustum: the eye, the fovY angle, the near plane at depth 0 and the far plane at depth 1](img/frustum.svg)

| Parameter | Meaning | Typical value |
|-----------|---------|---------------|
| `fovY` | vertical field of view, **radians**. Narrow zooms in, wide fits more | `sn_math_degToRad(60.0F)` |
| `aspect` | viewport width / height. A wrong value stretches the image | `800.0F / 600.0F` |
| `zNear` | distance to the near plane, `> 0`. Do not make it tiny: depth precision concentrates near it | `0.1F` |
| `zFar` | distance to the far plane, `> zNear` | `100.0F` |

What it does to a view-space point `(x, y, z)` at distance `d = -z`, with `f = 1 / tan(fovY / 2)`:

| Clip component | Value | After `÷ w` |
|----------------|-------|-------------|
| `x` | `(f / aspect) · x` | shrinks with distance: perspective |
| `y` | `-f · y` | flipped: up on screen |
| `z` | depth row | 0 at the near plane, 1 at the far plane (not linear in `d`) |
| `w` | `d` | the divisor |

The window is fixed at 800×600 today, so `aspect` is a constant; how callers learn the viewport size after a resize is still open.

## Normals: the normal matrix

Lighting needs each surface normal in world space. Multiplying a normal by the model matrix is wrong when the model has a non-uniform scale: a plane stretched along Y gets a normal that no longer points away from it. The right matrix is the **inverse transpose** of the model's upper 3x3, the *normal matrix*. For a rotation plus uniform scale it equals the model's 3x3 up to a scale factor, which is why the mistake goes unnoticed until a mesh is stretched.

GL computes it in `shader.vert` (`transpose(inverse(mat3(pc.model))) * inNormal`), so callers pass only the model matrix and normals stay correct under any scale. The result is normalized in `shader.frag`. The matrix is identical for every vertex of a draw, so it is wasted work per vertex; it moves to the CPU, once per object, when per-object data exists (see [lighting](lighting.md#normals)).

## Putting it together

Multiply view and projection once per camera with `sn_math_mat4fViewProjection`, which fixes the order (`proj * view`; the swapped product compiles, runs and draws a wrong picture). Set it once per frame, then draw:

```c
snMat4f view, proj, viewProj;
sn_math_mat4fLookAt(&view, (snVector3f){0.0F, 0.0F, 3.0F},
                    (snVector3f){0.0F, 0.0F, 0.0F},
                    (snVector3f){0.0F, 1.0F, 0.0F});
sn_math_mat4fPerspective(&proj, sn_math_degToRad(60.0F), 800.0F / 600.0F,
                         0.1F, 100.0F);
sn_math_mat4fViewProjection(&viewProj, &view, &proj);

if (sn_gl_frameBegin() == SN_OK) {
    sn_gl_setViewProjection(&viewProj);  // once per camera
    sn_gl_draw(cube, &model);            // once per object
    sn_gl_frameEnd();
}
```

In the shader this becomes `gl_Position = pc.viewProj * pc.model * vec4(inPosition, 1.0)`: model first, then view, then projection.

### Without a camera

`sn_gl_frameBegin` resets `viewProj` to the **default view**, `sn_math_mat4fOrthographic(&m, -1, 1, -1, 1, -1, 1)`. It uses the same axes as a camera: +X right, **+Y up**, **+Z towards the viewer**. It shows the box from -1 to 1 on every axis, stretched to the window, with no perspective. `z = +1` is nearest and `z = -1` farthest. `ex_gl_triangle` works this way.

So meshes are always written in the same right-handed, Y-up system, with or without a camera. Vulkan NDC (Y down, +Z into the screen) is internal to the projection: GL users never write positions in it.

## Winding

Back faces are culled. Front faces are **counter-clockwise as seen from outside the mesh**: for a triangle `(a, b, c)`, `cross(b - a, c - a)` points outward. The pipeline uses `VK_FRONT_FACE_COUNTER_CLOCKWISE`, which Vulkan judges on screen; since the image is not mirrored, a triangle counter-clockwise as seen from the camera stays counter-clockwise on screen.

![A front face wound counter-clockwise is drawn; the same triangle seen from behind is clockwise and culled](img/winding.svg)

The default view follows the same rule: counter-clockwise as seen from +Z (towards you) is a front face. See [mesh](mesh.md#indices).

## Common mistakes

| Symptom | Likely cause |
|---------|--------------|
| Picture upside down | projection without the Y flip (an OpenGL-style matrix) |
| Nothing drawn | swapped `view * proj`; object behind the camera or outside `zNear..zFar`; triangles wound clockwise (culled) |
| Image stretched | `aspect` does not match the window |
| Object rotates around the wrong point | `T * R` vs `R * T`: the rightmost matrix acts first |
| Inside faces visible, outside missing | winding reversed |
| Angles off by a lot | degrees passed where radians are expected (`sn_math_degToRad`) |
