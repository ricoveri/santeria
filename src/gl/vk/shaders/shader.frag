#version 450

// FIXME: doc me
// FIXME: likely this will change a lot
// Fragment shader
// This shader is responsible for rendering the color of the fragment


// Input from the vertex shader
// (see src/gl/vk/shaders/shader.vert)
layout(location = 0) in vec3 fragColor;

// Output color
// This is the final color of the fragment
layout(location = 0) out vec4 outColor;

void main() {
    outColor = vec4(fragColor, 1.0);
}
