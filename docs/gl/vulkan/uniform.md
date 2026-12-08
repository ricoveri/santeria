# Vulkan: uniform buffers and descriptors

`vk_uniform.{h,c}` (`src/gl/vk/`) owns everything the shaders read through descriptors: today one uniform block, the light.

## What a descriptor is

A shader cannot see C variables or `VkBuffer` handles. It sees numbered slots (`layout(set = 0, binding = 0)`). A **descriptor** connects a slot to a real resource. Four objects are involved:

| Object | Role | Here |
|--------|------|------|
| `VkDescriptorSetLayout` | the slots of a set and their types | set 0: binding 0, uniform buffer, fragment stage |
| `VkDescriptorPool` | memory descriptor sets are allocated from | room for `SN_GL_MAX_FRAMES_IN_FLIGHT` sets |
| `VkDescriptorSet` | a filled-in set pointing at actual buffers | one per frame slot, pointing at that slot's UBO |
| pipeline layout | includes the set layouts, so the pipeline knows the slots | `vk_pipeline`, built from `sn_vk_uniform_getSetLayout()` |

`vkCmdBindDescriptorSets` makes a set current while recording; `sn_vk_draw_frameBegin` does it right after binding the pipeline ([draw](draw.md#frame-algorithm)).

## Light UBO

A UBO (uniform buffer object) is a small read-only GPU buffer that every shader invocation of a draw sees with the same values. Push constants are tiny (128 bytes guaranteed) and recorded per draw, which suits the model matrix. A UBO is bigger, lives in GPU-visible memory and is set about once per frame, which suits the light.

- One UBO per frame in flight (`SN_GL_MAX_FRAMES_IN_FLIGHT` = 2), so the CPU writes one slot while the GPU may still read the other.
- Created with `sn_vk_buffer_create` ([mesh](../mesh.md)): usage `UNIFORM_BUFFER`, memory `HOST_VISIBLE | HOST_COHERENT`, mapped once and kept mapped. A write is a plain copy; coherent memory needs no flush. There is no staging buffer: `sn_vk_draw_frameBegin` has waited on the slot's fence, so the GPU is done with the slot's buffer.
- Descriptor sets are written once at init, since the buffers never change.
- Every UBO starts zeroed (type 0, no light); `sn_gl_frameBegin` writes the no-light block explicitly each frame.
- The last write before `sn_gl_frameEnd` is what the GPU reads, for every draw of the frame. See [lighting](../lighting.md#one-light-per-frame).

### `snVkLightUBO` (std140, 80 bytes)

std140 puts a `vec3` on a 16-byte boundary and lets a scalar share its fourth slot. `SN_STATIC_ASSERT`s pin the size and the offsets; `shader.frag`'s `Light` block must match byte for byte.

| Offset | Field | GLSL |
|--------|-------|------|
| 0 | `position[3]` | `vec3 position` |
| 12 | `type` | `int type` (0 none, 1 spot) |
| 16 | `direction[3]` | `vec3 direction` (unit) |
| 28 | `range` | `float range` |
| 32 | `color[3]` | `vec3 color` |
| 44 | `intensity` | `float intensity` |
| 48 | `ambient[3]` | `vec3 ambient` |
| 60 | `pad0` | `float pad0` |
| 64 | `cosInner` | `float cosInner` |
| 68 | `cosOuter` | `float cosOuter` |
| 72 | `pad1[2]` | (struct padded to 80) |

## API

```c
snError sn_vk_uniform_init(VkDevice device, VkPhysicalDevice physicalDevice);
void    sn_vk_uniform_shutDown(VkDevice device);
VkDescriptorSetLayout sn_vk_uniform_getSetLayout(void);
VkDescriptorSet       sn_vk_uniform_getSet(snUInt32 frame);
void sn_vk_uniform_writeLight(snUInt32 frame, const snVkLightUBO *light);
```

- `sn_vk_uniform_init` runs in `sn_vk_init` after the depth resources and **before the graphics pipeline**, whose layout needs the set layout. Errors: `SN_ERR_VK_DESCRIPTOR_CREATE` (layout, pool, mapping or set allocation), `SN_ERR_VK_BUFFER_CREATE`, `SN_ERR_VK_MEMORY_ALLOC`.
- `sn_vk_uniform_shutDown` runs after `sn_vk_pipeline_shutDown` (the layout references the set layout) and before the device is destroyed. It unmaps and frees the buffers, destroys the pool (which frees the sets) and the set layout. Safe after a partial init and when called twice.
- `sn_vk_uniform_writeLight(frame, light)` only copies; call it for the frame slot that is open (`sn_vk_draw_getCurrentFrame()`).
- Swapchain recreation does not touch any of this.
