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

- **Build time.** `shaders/CMakeLists.txt` globs `shader*` sources, deletes stale `vk_shader*.h` headers at configure time, and registers a custom command per shader that runs `python3 glsl_header.py <src> <header>` (`python` on Windows). The `generate_shader_headers` target is part of `ALL`. The macro name is `SN_VK_<FILENAME_WITH_DOTS_AS_UNDERSCORES_UPPERCASE>`, e.g. `SN_VK_SHADER_VERT`.
- **Run time.** Shaders are compiled with **shaderc at startup**; no precompiled SPIR-V is shipped. `libshaderc_combined` is a required dependency (`cmake/deps.cmake`).
- To add a shader, drop `shader<name>.vert|frag` next to the others and re-run CMake configure (the glob needs it).

### Current shaders

- `shader.vert` (`#version 450`): no vertex input. A hard-coded 3-vertex triangle (positions and RGB colours) indexed with `gl_VertexIndex`; passes colour on `location = 0`. Marked `FIXME`: temporary until vertex buffers exist.
- `shader.frag`: outputs `vec4(fragColor, 1.0)`.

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
snError      sn_vk_pipeline_createGraphicsPipeline(VkDevice device, VkExtent2D swapChainExtent, VkFormat swapChainImageFormat);
void         sn_vk_pipeline_shutDown(VkDevice device);
VkRenderPass sn_vk_pipeline_getRenderPass(void);
VkPipeline   sn_vk_pipeline_getGraphicsPipeline(void);
```

`createGraphicsPipeline` (asserts positive extent and a defined format):

1. Compile vertex then fragment shader; create `VkShaderModule`s (`SN_ERR_VK_SHADER_MODULE_CREATE`). Both SPIR-V buffers and modules are kept in file-static state until shutdown.
2. Fixed-function state:

| State | Value |
|-------|-------|
| Dynamic state | `VIEWPORT`, `SCISSOR` (set per frame in [draw](draw.md); the viewport/scissor structs built here are unused) |
| Vertex input | none (0 bindings, 0 attributes) |
| Input assembly | triangle list, no primitive restart |
| Rasterizer | fill, line width 1, **cull back faces**, front face **clockwise**, no depth clamp/bias |
| Multisample | 1 sample, off |
| Colour blend | one attachment, write RGBA, blending off, no logic op |
| Pipeline layout | empty: no descriptor sets, no push constants (`SN_ERR_VK_PIPELINE_LAYOUT_CREATE`) |

3. Render pass (`SN_ERR_VK_PIPELINE_RENDERPASS_CREATE`): one colour attachment of the swapchain format, 1 sample, `LOAD_OP_CLEAR`, `STORE_OP_STORE`, `UNDEFINED → PRESENT_SRC_KHR`; one graphics subpass; one external dependency (colour-attachment-output stage → colour-attachment-output, write access) so the layout transition waits for the acquired image. No depth/stencil attachment.
4. `vkCreateGraphicsPipelines` (`SN_ERR_VK_PIPELINE_CREATE`).

`shutDown` destroys pipeline, layout, render pass, both shader modules, frees the SPIR-V buffers, and clears state. Everything checks for null handles first, so a partial init is safe.

Consequences of the design:
- The pipeline and render pass are built once and **not rebuilt on swapchain recreation**: only the extent changes (dynamic state) and the surface format is assumed stable. See [swapchain](swapchain.md#recreation).
- Because there is no vertex input yet, "model data" cannot be drawn; adding vertex buffers requires vertex input state and a new shader.
