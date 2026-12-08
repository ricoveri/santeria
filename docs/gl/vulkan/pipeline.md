# Vulkan: pipeline and shaders

Files under `src/gl/vk/`:

| File | Role |
|------|------|
| `vk_pipeline.{h,c}` | Render pass, pipeline layout, graphics pipeline, shader modules |
| `vk_shader.{h,c}` | GLSL → SPIR-V compilation with shaderc; SPIR-V file loading |
| `shaders/shader.vert`, `shaders/shader.frag` | The GLSL sources (edit these) |
| `shaders/vk_shader_vert.h`, `shaders/vk_shader_frag.h` | **Generated**, gitignored: GLSL embedded as C strings |
| `shaders/glsl_header.py`, `shaders/CMakeLists.txt` | Generator and its CMake wiring |

## Shader flow

```mermaid
flowchart LR
    A[shader.vert / shader.frag] -->|glsl_header.py at build time| B[vk_shader_*.h : SN_VK_SHADER_VERT / _FRAG strings]
    B -->|runtime| C[sn_vk_shader_compile : shaderc]
    C --> D[SPIR-V buffer]
    D --> E[vkCreateShaderModule]
    E --> F[graphics pipeline]
```

- **Build time.** `shaders/CMakeLists.txt` globs `shader*` sources, deletes stale `vk_shader*.h` headers at configure time, and registers a custom command per shader that runs `python3 glsl_header.py <src> <header>` (`python` on Windows). The command depends on the shader source and on `glsl_header.py`, so editing either regenerates the header on the next build. The `generate_shader_headers` target is part of `ALL`. The macro name is `SN_VK_<FILENAME_WITH_DOTS_AS_UNDERSCORES_UPPERCASE>`, e.g. `SN_VK_SHADER_VERT`.
- **Run time.** Shaders are compiled with **shaderc at startup**; no precompiled SPIR-V is shipped. `libshaderc_combined` is a required dependency (`cmake/deps.cmake`).
- To add a shader, drop `shader<name>.vert|frag` next to the others and re-run CMake configure (the glob needs it).
- **Generator limitation:** `glsl_header.py` drops blank lines and full-line `//` comments, then joins the remaining lines **without newlines** (only `#version` keeps one). A `//` comment after code on the same line therefore comments out everything after it, and shaderc reports `Missing entry point`. Put comments on their own lines.

### Current shaders

- `shader.vert` (`#version 450`): reads one `snGLVertex` per vertex: `inPosition` (location 0), `inColor` (1) and `inNormal` (2). Declares a `push_constant` block `{ mat4 model; mat4 viewProj; } pc` and writes `gl_Position = pc.viewProj * (pc.model * vec4(inPosition, 1.0))`. `viewProj` is GL's default view (an orthographic matrix) unless the caller sets a camera. Passes the colour (`location = 0`), the world-space position (1) and the world-space normal (2). The normal is `transpose(inverse(mat3(pc.model))) * inNormal`, so it stays perpendicular to the surface under non-uniform scale. The matrix is the same for the whole draw; it can move to the CPU once per-object data exists.
- `shader.frag`: reads the `Light` uniform block (`set = 0, binding = 0`, std140, see [uniform](uniform.md) and [lighting](../lighting.md)) and outputs `vec4(fragColor * lit, 1.0)`. `lit` starts as the light's ambient term (1 when no light is set, so the colour is unchanged) and, for a spot light (`type == 1`), adds `color * intensity * diffuse * cone * falloff`.

## Shader module API (`vk_shader.h`)

```c
snError sn_vk_shader_init(snMemoryAllocator *allocator);
void    sn_vk_shader_shutDown(void);

typedef enum { SN_VK_SHADER_TYPE_VERTEX, SN_VK_SHADER_TYPE_FRAGMENT } snVkShaderType;

typedef struct {
    const char *source;          // GLSL text
    const char *source_name;     // used in diagnostics
    size_t source_size;          // bytes, must be > 0
    snVkShaderType source_type;
} snVkGLSLCompileInput;

typedef struct {
    char *buffer;                // SPIR-V, allocated by the shader allocator
    size_t buffer_size;          // bytes
} snVkGLSLCompileOutput;

snError sn_vk_shader_compile(snVkGLSLCompileInput *input, snVkGLSLCompileOutput *output);
snError sn_vk_shader_loadSpvFromFile(const char *path, snFileBuffer *buffer);
```

- `sn_vk_shader_compile`: creates a shaderc compiler and default options, calls `shaderc_compile_into_spv` with entry point `"main"`, copies the SPIR-V into a buffer from the shader allocator, then releases shaderc objects. The caller frees `output->buffer`. Debug builds log the compile time in ms (`sn_time_getTicksNS`, so PAL must be initialized).
- Errors: `SN_ERR_VK_SHADER_COMPILE` (message carries shaderc's diagnostics), `SN_ERR_INOP` for an unknown shader type, allocator errors. On those error paths the shaderc objects are not released (leak).
- `sn_vk_shader_loadSpvFromFile`: wraps `sn_file_read` ([Core](../../Core.md#file-reading-fileh-filec)) with the shader allocator, for precompiled SPIR-V. Currently unused by the pipeline.

## Pipeline (`vk_pipeline.h`)

```c
snError      sn_vk_pipeline_init(snMemoryAllocator *allocator);
snError      sn_vk_pipeline_createGraphicsPipeline(VkDevice device, VkExtent2D swapChainExtent, VkFormat swapChainImageFormat, VkFormat depthFormat, VkDescriptorSetLayout setLayout);
void         sn_vk_pipeline_shutDown(VkDevice device);
VkRenderPass sn_vk_pipeline_getRenderPass(void);
VkPipeline   sn_vk_pipeline_getGraphicsPipeline(void);
VkPipelineLayout sn_vk_pipeline_getLayout(void);   // for vkCmdPushConstants and vkCmdBindDescriptorSets
```

`createGraphicsPipeline` (asserts positive extent and defined colour and depth formats):

1. Compile vertex then fragment shader; create `VkShaderModule`s (`SN_ERR_VK_SHADER_MODULE_CREATE`). Both SPIR-V buffers and modules are kept in file-static state until shutdown.
2. Fixed-function state:

| State | Value |
|-------|-------|
| Dynamic state | `VIEWPORT`, `SCISSOR` (set per frame in [draw](draw.md); the viewport/scissor structs built here are unused) |
| Vertex input | 1 binding (0, stride `sizeof(snGLVertex)` = 36, per vertex); 3 attributes, all `VK_FORMAT_R32G32B32_SFLOAT` on binding 0: location 0 at `offsetof(snGLVertex, position)` (0), 1 at `color` (12), 2 at `normal` (24) |
| Input assembly | triangle list, no primitive restart |
| Rasterizer | fill, line width 1, **cull back faces**, front face **counter-clockwise** (the [mesh winding convention](../mesh.md#indices); the Y-flipped projection keeps on-screen winding equal to the winding seen from the camera, see [Math](../../Math.md)), no depth clamp/bias |
| Multisample | 1 sample, off |
| Depth/stencil | depth test **on**, depth write **on**, compare `VK_COMPARE_OP_LESS` (a nearer fragment wins; the attachment is cleared to 1.0, the far plane), no depth-bounds or stencil test |
| Colour blend | one attachment, write RGBA, blending off, no logic op |
| Pipeline layout | one descriptor set layout, set 0 from `sn_vk_uniform_getSetLayout()` (binding 0: uniform buffer, fragment stage; see [uniform](uniform.md)), so `sn_vk_uniform_init` must run first; and one push constant range: `VK_SHADER_STAGE_VERTEX_BIT`, offset 0, `SN_VK_PUSH_SIZE` = 128 bytes (the minimum every device guarantees). Layout, from `vk_pipeline.h`: `model` at `SN_VK_PUSH_MODEL_OFFSET` (0), `viewProj` at `SN_VK_PUSH_VIEWPROJ_OFFSET` (64). `SN_STATIC_ASSERT`s pin both to `sizeof(snMat4f)`; the shader block must match (`SN_ERR_VK_PIPELINE_LAYOUT_CREATE`) |

3. Render pass (`SN_ERR_VK_PIPELINE_RENDERPASS_CREATE`), two attachments:
   - 0, colour: the swapchain format, 1 sample, `LOAD_OP_CLEAR`, `STORE_OP_STORE`, `UNDEFINED → PRESENT_SRC_KHR`.
   - 1, depth: the `depthFormat` argument ([swapchain](swapchain.md#depth-image)), 1 sample, `LOAD_OP_CLEAR`, `STORE_OP_DONT_CARE` (depth is not needed after the pass), stencil `DONT_CARE`, `UNDEFINED → DEPTH_STENCIL_ATTACHMENT_OPTIMAL`.

   One graphics subpass using both (colour reference, plus `pDepthStencilAttachment` → 1). One external dependency:
   - src: colour-attachment-output and late-fragment-tests stages, depth-attachment write access.
   - dst: colour-attachment-output and early-fragment-tests stages, colour and depth-attachment write access.

   It makes the colour layout transition wait for the acquired image. It also orders this frame's depth clear and writes after the previous frame's depth writes, because one depth image is shared by every frame in flight.
4. `vkCreateGraphicsPipelines` (`SN_ERR_VK_PIPELINE_CREATE`).

`shutDown` destroys pipeline, layout, render pass, both shader modules, frees the SPIR-V buffers, and clears state. Everything checks for null handles first, so a partial init is safe.

Consequences of the design:
- The pipeline and render pass are built once and **not rebuilt on swapchain recreation**: only the extent changes (dynamic state), and the surface and depth formats are assumed stable. See [swapchain](swapchain.md#recreation).
- The vertex input is built from `snGLVertex` ([mesh](../mesh.md)), so every draw must bind an interleaved buffer of that type at binding 0. Changing the vertex layout means changing the struct, these descriptions and `shader.vert` together.
