# Tutorials

Step-by-step guides to drawing with the GL API. They assume you know C and have built the engine ([Building](../Building.md)), but not that you know 3D graphics. The [reference pages](../README.md) describe every function in detail; the tutorials show how to use them together.

Read them in order: each one builds on the previous.

| # | Tutorial | You learn | Example to run |
|---|----------|-----------|----------------|
| 1 | [Drawing polygons: a triangle](gl-01-triangle.md) | Engine setup, vertices, indices, winding, meshes, the frame loop; quads and other polygons as triangles | `ex_gl_triangle` |
| 2 | [The coordinate system](gl-02-coordinates.md) | The axes your positions use (the same with and without a camera), what the camera changes, winding | – |
| 3 | [Transforming meshes](gl-03-transforms.md) | Model matrices: move, rotate, scale, order, pivots, many copies of one mesh, animation | `ex_gl_cube`, `ex_gl_cube_rotation`, `ex_gl_cube_scale`, `ex_gl_2cubes` |
| 4 | [The camera](gl-04-camera.md) | View and projection matrices, moving and orbiting the camera, zoom, aspect, near and far | `ex_gl_cube` |

Run an example with `build/examples/<name>` after `cmake --build build`. The examples live in `examples/`.
