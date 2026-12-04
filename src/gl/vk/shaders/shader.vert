#version 450

// shader.vert
// ~~~~~~~~~~~
// The vertex shader receives the vertex data from the vertex buffer.
// The inputs match snGLVertex (see include/santeria/gl/gl_mesh.h) and the
// vertex input state in src/gl/vk/vk_pipeline.c.
//
// NOTE: glsl_header.py joins lines without newlines and only strips
// full-line comments, so never put a // comment after code on the same line.

// snGLVertex.position
layout(location = 0) in vec3 inPosition;
// snGLVertex.color
layout(location = 1) in vec3 inColor;
// snGLVertex.normal (unused until lighting)
layout(location = 2) in vec3 inNormal;

// Per-draw data, pushed by sn_gl_draw (see the push constant range in
// vk_pipeline.c). model maps model space to world space.
layout(push_constant) uniform PushConstants {
    mat4 model;
} pc;

// Passed to the fragment shader
layout(location = 0) out vec3 fragColor;

// The entry point for the vertex shader
void main() {
    // No view or projection yet: the transformed position is used as a
    // clip-space position
    gl_Position = pc.model * vec4(inPosition, 1.0);

    // Pass the color to the fragment shader
    fragColor = inColor;
}
