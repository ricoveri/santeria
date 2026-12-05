# Tutorial 2: The coordinate system

A position like `(0.5, 0.5, 0)` only means something once you know which axes it is measured along. GL has **one** answer, with or without a camera. This tutorial explains it. The full reference, with every intermediate space, is [GL transforms](../gl/transforms.md).

## One system everywhere

Every position you give GL (mesh vertices, translations, camera positions) uses the same axes:

- **+X right**
- **+Y up**
- **+Z towards you**, out of the screen

![View space (+X right, +Y up, +Z towards you; the camera looks down -Z) next to Vulkan NDC (+X right, +Y down, +Z into the screen)](../gl/img/axes.svg)

This is a **right-handed** system: point your right thumb along +X and your index finger along +Y; your middle finger, bent towards you, points along +Z. It is the convention of OpenGL, glTF and most modeling tools, so meshes exported from them fit.

- **Y up.** The ground is the X-Z plane.
- A camera looks down its own **-Z**. Placed at `(0, 0, 3)` and looking at the origin, it sees +X on its right, +Y up, and +Z pointing back at it.
- **Positive rotation angles turn counter-clockwise** when you look down the axis towards the origin (from +Y looking down, a positive turn about Y goes counter-clockwise). Angles are in radians: use `sn_math_degToRad`.

The right side of the diagram is Vulkan's own system (NDC), where Y points down and +Z goes into the screen. You never write positions in it: the camera's projection converts to it for you, Y flip included.

## What the camera changes

The camera does not change the axes. It only changes **what part of the world you see, and how**:

| | Without a camera (default view) | With a camera |
|---|---|---|
| Axes | +X right, +Y up, +Z towards you | the same |
| Visible region | the box from -1 to 1 on every axis | whatever the camera sees ([tutorial 4](gl-04-camera.md)) |
| Stretched to the window | yes: one unit of X is wider on screen than one of Y (800×600) | no, given the right aspect ratio |
| Perspective | none: far things do not shrink | yes |
| Nearest / farthest | `z = 1` / `z = -1` | from `zNear` to `zFar` in front of the camera |
| Units | fractions of the visible box | yours: pick one (meters is a good choice) and stick to it |
| Used by | `ex_gl_triangle`, quick 2D tests | `ex_gl_cube`, any 3D scene |

You are **without a camera** until you call `sn_gl_setViewProjection` in a frame: every `sn_gl_frameBegin` resets to the default view, `sn_math_mat4fOrthographic(&m, -1, 1, -1, 1, -1, 1)`. It is a camera like any other, just a fixed one without perspective.

So the same mesh data works in both: a triangle written for `ex_gl_triangle` shows the same way up, with the same winding, once you add a camera. Only its size and position on screen change.

## Model space and world space

Each mesh has its own coordinates, **model space**: the ones you wrote into its vertices. A cube from -0.5 to 0.5 is centered on its own origin. The model matrix you pass to `sn_gl_draw` places it in **world space**, the shared space of your scene ([tutorial 3](gl-03-transforms.md)). Both use the same axes.

## Winding

Front faces are counter-clockwise **as seen from outside** the mesh, that is, from where they should be visible. For a triangle `(a, b, c)`, `cross(b - a, c - a)` points outward. For a flat shape facing you (+Z), that means counter-clockwise as you look at the screen. The rule is the same with and without a camera. Most model files (glTF, Blender exports) already follow it.

![A front face wound counter-clockwise is drawn; the same triangle seen from behind is clockwise and culled](../gl/img/winding.svg)

## Checklist

| Question | Answer |
|----------|--------|
| Is my shape missing? | Wrong winding (it faces away), or outside the visible region (default view: outside -1..1 on any axis). |
| Is my circle an ellipse? | The default view stretches to the window. Use a camera with the right aspect ratio. |
| Which way is +Z? | Towards you, always. |

Next: [Tutorial 3: Transforming meshes](gl-03-transforms.md).
