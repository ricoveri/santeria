# Graphics Library (renderer)

## Overview

`gl.h` implements a high-level graphics rendering API using [Vulkan](vulkan.org)

## Key responsibilities

- **Abstraction**: Abstracting Vulkan API to provide a simplified interface for graphics rendering.
- **Vulkan primitives management**: Managing GPU resources such as buffers, textures, and shaders. Handling window and surface creation for rendering contexts.
- **Rendering techniques**: Implementing rendering techniques like shadow mapping, post-processing, and anti-aliasing.

## Vulkan diagram

![Vulkan Diagram](images/vulkan-diagram.webp)
Source: https://www.reddit.com/r/vulkan/comments/he1oo0/simple_vulkan_mental_model/
