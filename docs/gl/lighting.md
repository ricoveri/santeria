# Lighting

One light per frame, set with `sn_gl_setLight`. Only **spot lights** exist for now. The light is described by `snGLLight` (`santeria/gl/gl_light.h`); the data reaches the GPU through a uniform buffer ([uniform](vulkan/uniform.md)).

| Header | Sources |
|--------|---------|
| `santeria/gl/gl_light.h`, `santeria/gl/gl_core.h` | `src/gl/gl_core.c`, `src/gl/vk/vk_uniform.{h,c}`, `src/gl/vk/shaders/shader.{vert,frag}` |

## API

```c
typedef enum snGLLightType {
    SN_GL_LIGHT_NONE = 0,  // no light: vertex colors unchanged
    SN_GL_LIGHT_SPOT = 1,
} snGLLightType;

typedef struct snGLLight {
    snGLLightType type;    // SN_GL_LIGHT_SPOT
    snVector3f position;   // world space
    snVector3f direction;  // world space, any length but zero (normalized by GL)
    snColor3f color;
    snFloat32 intensity;   // multiplier of color, >= 0
    snFloat32 range;       // distance where the light reaches zero, > 0
    snFloat32 innerCone;   // half-angle, radians: full light inside
    snFloat32 outerCone;   // half-angle, radians: no light outside
    snColor3f ambient;     // added to every surface
} snGLLight;

snError sn_gl_setLight(const snGLLight *light);
```

```c
if (sn_gl_frameBegin() == SN_OK) {
    sn_gl_setViewProjection(&viewProj);
    sn_gl_setLight(&(snGLLight){
        .type = SN_GL_LIGHT_SPOT,
        .position = {0.0F, 4.0F, 0.0F},
        .direction = {0.0F, -1.0F, 0.0F},
        .color = {1.0F, 1.0F, 1.0F},
        .intensity = 2.0F,
        .range = 12.0F,
        .innerCone = sn_math_degToRad(15.0F),
        .outerCone = sn_math_degToRad(28.0F),
        .ambient = {0.05F, 0.05F, 0.05F},
    });
    sn_gl_draw(mesh, &model);
    sn_gl_frameEnd();
}
```

`ex_gl_cube_spotlight` shows it: a light orbiting above a stretched cube on a floor.

## One light per frame

Valid only between `sn_gl_frameBegin` and `sn_gl_frameEnd`, like the camera, but with one difference. `sn_gl_setViewProjection` goes through push constants, which are recorded into the command buffer in call order, so the camera can change between draws. `sn_gl_setLight` writes a uniform buffer that the GPU reads when the frame runs, after every call has been made. So **the last `sn_gl_setLight` of a frame applies to every draw of that frame, including draws made before it**. A second call is not an error; it overwrites the first. Call it once, before the draws. Per-draw lights would need a dynamic UBO offset or a light index (not planned).

`sn_gl_frameBegin` resets the light to none: the block is rewritten with `type = 0` and ambient `(1, 1, 1)`, so the shader outputs the vertex color unchanged. Code that never calls `sn_gl_setLight` renders exactly as before lighting existed.

| Result | When |
|--------|------|
| `SN_ERR_GL_FRAME_NOT_STARTED` | outside `frameBegin`/`frameEnd` |
| `SN_ERR_GL_INVALID_ARGUMENT` | `light` is `NULL`; `type` is not `SN_GL_LIGHT_SPOT`; `direction` has zero length; `range <= 0`; `intensity < 0`; cones not `0 <= innerCone <= outerCone < pi/2` (NaN fails too) |

On the CPU, GL normalizes `direction` and converts the cone half-angles to cosines (`cosInner`, `cosOuter`), so the shader does no trigonometry.

## The math

Done per fragment in `shader.frag`, because a spot light's direction to the surface changes across a face. `shader.vert` provides the world-space position and normal.

```glsl
vec3 N = normalize(fragWorldNormal);
vec3 toLight = light.position - fragWorldPos;
float dist = length(toLight);
vec3 L = toLight / dist;

float diffuse = max(dot(N, L), 0.0);
float cone = smoothstep(light.cosOuter, light.cosInner, dot(-L, light.direction));
float falloff = clamp(1.0 - dist / light.range, 0.0, 1.0);
falloff = falloff * falloff;

lit = ambient + color * intensity * diffuse * cone * falloff;
outColor = vertexColor * lit;
```

- **Diffuse (Lambert):** surfaces facing the light get more of it; surfaces facing away get none. No specular.
- **Cone:** `dot(-L, direction)` is the cosine of the angle between the cone axis and the line to the surface point. A larger cosine means a smaller angle, so `smoothstep(cosOuter, cosInner, ...)` is 0 outside the outer angle, 1 inside the inner angle and a smooth blend between them. A wide gap between the two angles gives a soft edge; equal angles give a hard one.
- **Falloff:** 1 at the light, 0 at `range`, squared for a smooth tail.
- **Ambient:** added regardless of the light, so surfaces outside the cone are not pure black. The vertex color is the surface albedo.
- There is no shadowing: the light shines through geometry.

## Normals

Lighting uses `snGLVertex.normal`: model-space and unit length (see [mesh](mesh.md)). The vertex shader turns it into a world-space normal with the inverse transpose of the model matrix, so non-uniform scale keeps normals correct (see [transforms](transforms.md#normals-the-normal-matrix)). That matrix is computed per vertex in the shader for now, because the push constant block (128 bytes: `model`, `viewProj`) has no room for it. It is meant to move to the CPU, once per object, when a per-object buffer exists (tracked in issue #71).

## Not covered yet

Directional and point lights (new `snGLLightType` values and a shader branch; the UBO and the function signature stay), several lights at once, specular, shadows.
