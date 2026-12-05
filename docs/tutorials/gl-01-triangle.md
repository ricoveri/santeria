# Tutorial 1: Drawing polygons, starting with a triangle

By the end you will have a window showing a red, green and blue triangle, and you will know how to turn any convex polygon into something the GPU can draw. The finished program is `examples/ex_gl_triangle.c`.

## 1. Bring the engine up

GL sits on top of two other modules: [Memory](../Memory.md) (an allocator) and [PAL](../pal/README.md) (the window and events). Bring them up in that order, then GL:

```c
#include <stdio.h>

#include "santeria/error.h"
#include "santeria/gl/gl_core.h"
#include "santeria/gl/gl_mesh.h"
#include "santeria/math/math_matrix.h"
#include "santeria/memory/memory.h"
#include "santeria/pal/pal_core.h"

static snMemoryAllocator* allocator = NULL;

int main(void) {
    if (sn_mem_allocatorNew(&allocator, SN_MALLOC_TYPE_STDC) != SN_OK) {
        return -1;
    }
    if (sn_pal_init(&(snPALInitParams){
            .core_allocator = allocator,
            .gfx_allocator = allocator,
        }) != SN_OK) {
        printf("Error: %s\n", sn_err_getLastError());
        return -1;
    }
    if (sn_gl_init(&(snGLInitParams){.allocator = allocator}) != SN_OK) {
        printf("Error: %s\n", sn_err_getLastError());
        return -1;
    }
    // ... steps 2 to 5 go here ...
}
```

`sn_gl_init` opens an 800×600 window and sets up Vulkan. Every function that can fail returns an `snError`; `SN_OK` is success, and `sn_err_getLastError()` holds a message for anything else. (The full example also shuts everything down on the error paths; see step 5.)

## 2. Describe the vertices

The GPU only draws triangles. A triangle is three **vertices**, and each vertex is an `snGLVertex`:

```c
typedef struct snGLVertex {
    snVector3f position;  // where the vertex is
    snColor3f color;      // its color, red/green/blue from 0 to 1
    snVector3f normal;    // which way the surface faces (not used yet)
} snGLVertex;
```

Positions use the same axes everywhere in GL: **+X right, +Y up, +Z towards you**. Without a camera (tutorial 4 adds one), GL shows the box from -1 to +1 on every axis, stretched to the window: `(-1, -1)` is the bottom-left corner and `(1, 1)` the top-right. Keep `z` at 0 for now. [Tutorial 2](gl-02-coordinates.md) explains this in depth.

![The triangle in the default view: vertex 0 at (0, 0.5) red at the top, vertex 1 at (0.5, -0.5) green bottom-right, vertex 2 at (-0.5, -0.5) blue bottom-left; indices 0, 2, 1 go counter-clockwise](img/triangle.svg)

```c
static const snGLVertex k_vertices[] = {
    // position              color                normal
    {{0.0F, 0.5F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},    // top, red
    {{0.5F, -0.5F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},   // bottom-right, green
    {{-0.5F, -0.5F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 1.0F}},  // bottom-left, blue
};
```

Colors are given per vertex; the GPU blends them across the triangle, which is why the middle comes out as a mix.

## 3. Connect them with indices, in the right order

Vertices are points; **indices** say which points form a triangle. Every 3 indices are one triangle:

```c
static const snUInt16 k_indices[] = {0, 2, 1};
```

The order matters. GL draws only the **front** of a triangle, and the front is the side from which its vertices go **counter-clockwise**. Here: top (0), bottom-left (2), bottom-right (1) is counter-clockwise as you look at it. With `{0, 1, 2}` the triangle would face away from you and nothing would appear. This is called back-face culling: in a closed shape such as a cube, it skips the faces pointing away from the viewer, which are hidden anyway.

## 4. Upload the mesh

A **mesh** is vertices and indices copied to GPU memory. Create it once, after `sn_gl_init`:

```c
snGLMesh* triangle = NULL;
snError err = sn_gl_meshNew(&triangle, &(snGLMeshNewParams){
                                           .vertices = k_vertices,
                                           .vertexCount = 3,
                                           .indices = k_indices,
                                           .indexCount = 3,
                                       });
if (err != SN_OK) {
    printf("Error: %s\n", sn_err_getLastError());
}
```

The arrays are copied, so you may free or reuse them right away. The rules (`SN_ERR_GL_MESH_INVALID` otherwise): at least one vertex and at most `SN_GL_MESH_MAX_VERTICES` (65 536), and an index count that is a non-zero multiple of 3, with every index pointing to an existing vertex.

## 5. Draw it every frame, then shut down

Each loop iteration processes window events and draws one frame. A frame is `sn_gl_frameBegin`, any number of `sn_gl_draw` calls, then `sn_gl_frameEnd`:

```c
// Every draw takes a model matrix (tutorial 3). Identity: no transform.
snMat4f model;
sn_math_mat4fIdentity(&model);

snPALEvent event;
while (true) {
    sn_pal_pollEvents(&event);
    if (event == SN_PAL_EVT_QUIT) {
        break;
    }
    if (sn_gl_frameBegin() == SN_OK) {
        sn_gl_draw(triangle, &model);
        sn_gl_frameEnd();
    }
}

// Shut down in reverse order. The mesh must go before GL.
sn_gl_meshDestroy(triangle);
sn_gl_shutDown();
sn_pal_shutDown();
sn_mem_allocatorDestroy(allocator);
```

When `sn_gl_frameBegin` returns anything but `SN_OK`, skip the frame: no draws and no `sn_gl_frameEnd`. That happens on purpose while the window is minimized (`SN_ERR_VK_DRAW_WINDOW_MINIMIZED`) and right after a resize (`SN_ERR_VK_DRAW_SWAPCHAIN_RECREATED`); the next frame works again.

Run `build/examples/ex_gl_triangle` to see the result.

## 6. Other polygons are triangles too

Anything you draw is built from triangles. A quad is two:

![A quad split into triangles 0,1,2 and 2,3,0; a hexagon split into a fan of six triangles around a center vertex](img/polygon-fan.svg)

```c
// A square, corners counter-clockwise:
// top-left, bottom-left, bottom-right, top-right
static const snGLVertex k_quad[] = {
    {{-0.5F, 0.5F, 0.0F}, {1.0F, 0.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
    {{-0.5F, -0.5F, 0.0F}, {0.0F, 1.0F, 0.0F}, {0.0F, 0.0F, 1.0F}},
    {{0.5F, -0.5F, 0.0F}, {0.0F, 0.0F, 1.0F}, {0.0F, 0.0F, 1.0F}},
    {{0.5F, 0.5F, 0.0F}, {1.0F, 1.0F, 1.0F}, {0.0F, 0.0F, 1.0F}},
};
static const snUInt16 k_quadIndices[] = {0, 1, 2, 2, 3, 0};
```

Both triangles keep the corners' counter-clockwise order, and they share vertices 0 and 2: indices let one vertex serve several triangles.

Any **convex** polygon (no dents) works the same way, as a **fan**: one center vertex, a ring of corners in counter-clockwise order, and triangles `(0, k, k + 1)`. This builds a regular polygon with `sides` corners:

```c
#include <math.h>

enum { MAX_SIDES = 32 };

// Fills vertices (1 + sides) and indices (3 * sides) for a regular polygon
// of the given radius, centered on the origin.
static void makePolygon(int sides, snFloat32 radius,
                        snGLVertex vertices[MAX_SIDES + 1],
                        snUInt16 indices[3 * MAX_SIDES]) {
    snGLVertex center = {{0.0F, 0.0F, 0.0F}, {1.0F, 1.0F, 1.0F},
                         {0.0F, 0.0F, 1.0F}};
    vertices[0] = center;
    for (int k = 0; k < sides; k++) {
        snFloat32 angle = 2.0F * 3.14159265F * (snFloat32)k / (snFloat32)sides;
        // Growing angles go counter-clockwise (+X towards +Y)
        vertices[1 + k] = (snGLVertex){
            {radius * cosf(angle), radius * sinf(angle), 0.0F},
            {0.5F + (0.5F * cosf(angle)), 0.5F + (0.5F * sinf(angle)), 0.5F},
            {0.0F, 0.0F, 1.0F}};
        indices[(3 * k) + 0] = 0;
        indices[(3 * k) + 1] = (snUInt16)(1 + k);
        indices[(3 * k) + 2] = (snUInt16)(1 + ((k + 1) % sides));
    }
}
```

Upload it with `vertexCount = sides + 1` and `indexCount = 3 * sides`. With many sides it approaches a circle.

A **concave** polygon (a star, an L shape) cannot always be drawn as a fan from one corner: some fan triangles would fall outside the shape. Split it into convex pieces, or into triangles by hand.

## Things to try

- Swap two indices and watch the triangle disappear: it now faces away.
- Give every vertex the same color: the triangle becomes flat.
- Draw the hexagon. Notice it is not round on screen: the default view stretches to the 800×600 window. [Tutorial 2](gl-02-coordinates.md) explains why, and [tutorial 4](gl-04-camera.md) fixes it with a camera.

Next: [Tutorial 2: The coordinate system](gl-02-coordinates.md).
