# Tutorial 2: The coordinate systems

A position like `(0.5, 0.5, 0)` only means something once you know which axes it is measured along. As a user of GL you work in one of two systems, depending on whether you set a camera. This tutorial explains both, and how to tell which one you are in. The full reference, with every intermediate space, is [GL transforms](../gl/transforms.md).

## Two modes

| | Without a camera | With a camera |
|---|---|---|
| Your positions are in | **NDC** (normalized device coordinates) | **World space** (after the model matrix) |
| +X | right | right, as seen from a camera looking down -Z |
| +Y | **down** | **up** |
| +Z | into the screen (depth, 0..1) | **towards the viewer** |
| Visible range | x and y in -1..1, z in 0..1 | whatever the camera sees (tutorial 4) |
| Units | fractions of the window | yours: pick one (meters is a good choice) and stick to it |
| Perspective | none: far things do not shrink | yes |
| Used by | `ex_gl_triangle`, quick 2D tests | `ex_gl_cube`, any 3D scene |

You are **without a camera** until you call `sn_gl_setViewProjection` in a frame: every `sn_gl_frameBegin` resets the camera to the identity matrix, which passes positions straight through to NDC.

![View space (+X right, +Y up, +Z towards you; the camera looks down -Z) next to Vulkan NDC (+X right, +Y down, +Z into the screen)](../gl/img/axes.svg)

## Without a camera: NDC

NDC is the GPU's own coordinate system, the one Vulkan rasterizes in:

- The window is the square from `(-1, -1)` at the **top-left** to `(+1, +1)` at the bottom-right. Y grows **downwards**, unlike in school math.
- The square is stretched to the window. The window is 800×600, so one unit of X is wider on screen than one unit of Y: a square in NDC shows as a wide rectangle, and a circle as an ellipse.
- Z is depth, from 0 (nearest) to 1 (farthest). Anything outside 0..1 is clipped away. Keep it at 0.
- There is no perspective. Z does not make anything smaller.

NDC is handy for a first triangle or a flat overlay. For anything 3D, use a camera.

## With a camera: a right-handed, Y-up world

Once a camera is set, you describe positions in **world space**, the shared space of your scene, and the camera's matrices turn them into NDC for you. The engine's math module uses the same convention as OpenGL and most modeling tools:

- **Right-handed**: point your right thumb along +X and your index finger along +Y; your middle finger, bent towards you, points along +Z.
- **Y up.** The ground is the X-Z plane.
- A camera looks down its own **-Z**. Placed at `(0, 0, 3)` and looking at the origin, it sees +X on its right, +Y up, and +Z pointing back at it.
- **Positive rotation angles turn counter-clockwise** when you look down the axis towards the origin (from +Y looking down, a positive turn about Y goes counter-clockwise). Angles are in radians: use `sn_math_degToRad`.

The camera's projection flips Y for you, so "up" in the world is up on screen. You never deal with Vulkan's downward Y once a camera is set.

### Model space

Each mesh also has its own coordinates, **model space**: the ones you wrote into its vertices. A cube from -0.5 to 0.5 is centered on its own origin. The model matrix you pass to `sn_gl_draw` places it in the world ([tutorial 3](gl-03-transforms.md)). Model space uses the same axes as world space: right-handed, Y up.

## Winding in both modes

Front faces are counter-clockwise **as seen from where they should be visible**:

- With a camera: counter-clockwise as seen from **outside** the mesh. For a triangle `(a, b, c)`, `cross(b - a, c - a)` points outward. Most model files (glTF, Blender exports) already follow this.
- Without a camera: counter-clockwise **on screen**, remembering that Y points down. That is why `ex_gl_triangle` lists its vertices top, bottom-left, bottom-right.

![A front face wound counter-clockwise is drawn; the same triangle seen from behind is clockwise and culled](../gl/img/winding.svg)

## Moving data between the two

A shape written for NDC can be reused under a camera by negating its Y (`y` becomes `-y`): NDC Y points down and world Y points up, so the negation keeps the picture the same way up. The picture does not change, so neither does its winding: keep the indices. For example, the triangle from tutorial 1 becomes:

```c
// World space, Y up: the same triangle, the same way up
static const snGLVertex k_worldTriangle[] = {
    {{0.0F, 0.5F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},   // top
    {{0.5F, -0.5F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},  // bottom-right
    {{-0.5F, -0.5F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 1.0F}}, // bottom-left
};
static const snUInt16 k_worldIndices[] = {0, 2, 1};
```

Seen from a camera at `(0, 0, 3)`, top, bottom-left, bottom-right is still counter-clockwise, so the indices stay `{0, 2, 1}`.

## Checklist

| Question | Answer |
|----------|--------|
| Is my shape upside down? | You wrote Y-up data without a camera (or Y-down data with one). |
| Is my shape missing? | Wrong winding, or outside the visible range (NDC: outside -1..1, or z outside 0..1). |
| Is my circle an ellipse? | You are in NDC, which stretches to the window. Use a camera with the right aspect ratio. |
| Which way is +Z? | Towards the viewer with a camera; into the screen without one. |

Next: [Tutorial 3: Transforming meshes](gl-03-transforms.md).
