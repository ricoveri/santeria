# Vulkan: physical and logical device

Files: `src/gl/vk/vk_devices.h`, `src/gl/vk/vk_devices.c`. Internal to the renderer; singleton state.

Responsibilities: choose a GPU that can render to the window surface, create the `VkDevice`, and expose queues and queue-family indices to the other submodules.

## Physical device selection

`sn_vk_dev_pickPhysicalDevice(instance, surface)` enumerates devices and keeps the **first suitable one**. There is no scoring: discrete GPUs are not preferred over integrated ones, so device order from the loader decides. A device is suitable when **all** of these hold:

| Check | How |
|-------|-----|
| Graphics queue family | Some family has `VK_QUEUE_GRAPHICS_BIT` |
| Present queue family | Some family returns true from `vkGetPhysicalDeviceSurfaceSupportKHR` for the window surface |
| Required device extensions | `VK_KHR_swapchain` (`SN_VK_REQUIRED_DEVICE_EXTENSIONS`) is advertised |
| Adequate swapchain | At least one surface format **and** one present mode (`sn_vk_swap_querySwapChainSupport`, see [swapchain](swapchain.md)) |

Every candidate is logged at `INFO` ("found physical device", "SUITABLE / NOT SUITABLE"); properties and failed checks are logged at debug/error level.

Queue-family scan: families are walked in index order and the scan stops as soon as both a graphics and a presentation family have been seen. Each time a family qualifies it overwrites the stored index for that role, so when one family supports both, that family is used for both; otherwise the graphics and presentation indices differ. The indices are stored in `g_vk_dev_physicalDeviceInfo` only for the chosen device.

Errors: `SN_ERR_VK_NO_PHYSICAL_DEVICES`, `SN_ERR_VK_NO_SUITABLE_PHYSICAL_DEVICE`, allocator errors, `SN_ERR_VK_NO_SUITABLE_QUEUE_FAMILIES` (queue-property array allocation failure; surfaces as "not suitable").

## Logical device

`sn_vk_dev_createLogicalDevice()`:
- Builds one `VkDeviceQueueCreateInfo` if graphics and presentation share a family, else two. Each requests **one queue, priority 1.0** (priority floats are heap-allocated from the device allocator and freed afterwards).
- No physical-device features are enabled (zeroed `VkPhysicalDeviceFeatures`), no device layers (deprecated, intentionally 0), and the single extension `VK_KHR_swapchain`.
- Error: `SN_ERR_VK_LOGICAL_DEVICE_CREATE`, or `SN_ERR_VK_NO_SUITABLE_QUEUE_FAMILIES` if indices were never recorded. If `vkCreateDevice` fails, the temporary queue-info allocations are not freed (leak on that error path).

## API reference

```c
snError  sn_vk_dev_init(snMemoryAllocator *allocator);
void     sn_vk_dev_shutDown(void);
```
`shutDown` destroys the logical device (if any) and clears the physical device, allocator and flag.

```c
snError  sn_vk_dev_pickPhysicalDevice(VkInstance instance, VkSurfaceKHR surface);
snError  sn_vk_dev_createLogicalDevice(void);
```

Getters (all assert the submodule is initialized and the needed handle exists, except `peek`):

| Function | Returns |
|----------|---------|
| `VkPhysicalDevice sn_vk_dev_getPhysicalDevice(void)` | Chosen GPU |
| `VkDevice sn_vk_dev_getLogicalDevice(void)` | Logical device |
| `VkDevice sn_vk_dev_peekLogicalDevice(void)` | Logical device or `VK_NULL_HANDLE`; no assertion, for teardown after a failed init |
| `VkQueue sn_vk_dev_getGraphicsQueue(void)` | Queue 0 of the graphics family (`vkGetDeviceQueue` per call) |
| `VkQueue sn_vk_dev_getPresentationQueue(void)` | Queue 0 of the presentation family |
| `snUInt32 sn_vk_dev_getGraphicsQueueFamilyIndex(void)` | Graphics family index |
| `snUInt32 sn_vk_dev_getPresentationQueueFamilyIndex(void)` | Presentation family index |

```c
snBool sn_vk_dev_findMemoryType(VkPhysicalDevice physicalDevice, snUInt32 typeBits,
                                VkMemoryPropertyFlags properties, snUInt32 *typeIndex);
```
Writes the index of the first memory type allowed by `typeBits` (from `VkMemoryRequirements::memoryTypeBits`) that has every flag in `properties`, and returns true; returns false when there is none. Shared by [buffers](../mesh.md) and the [depth image](swapchain.md#depth-image).

Private types: `snVkQueueFamilySupportDetails` (found flags + indices) and `snVkCheckQueFamilySupportParams` (device, properties, surface, out details).

Allocator use: temporary arrays (physical devices, queue-family properties, extension properties, queue create infos) come from the device allocator and are freed before return.
