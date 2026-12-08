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
// snGLVertex.normal
layout(location = 2) in vec3 inNormal;

// Push constants (see SN_VK_PUSH_* in vk_pipeline.h).
// model (offset 0) maps model space to world space; pushed by sn_gl_draw.
// viewProj (offset 64) maps world space to clip space; pushed by
// sn_gl_setViewProjection, reset to identity by sn_gl_frameBegin.
layout(push_constant) uniform PushConstants {
    mat4 model;
    mat4 viewProj;
} pc;

// Passed to the fragment shader
layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec3 fragWorldPos;
layout(location = 2) out vec3 fragWorldNormal;

// The entry point for the vertex shader
void main() {
    vec4 worldPos = pc.model * vec4(inPosition, 1.0);

    // world first, then view and projection
    gl_Position = pc.viewProj * worldPos;

    // Pass the color and the world-space position to the fragment shader
    fragColor = inColor;
    fragWorldPos = worldPos.xyz;

    // Normals use the inverse transpose of the model matrix so they stay
    // perpendicular to the surface under non-uniform scale. It is the same for
    // the whole draw; it moves to the CPU once per-object data exists.
    fragWorldNormal = transpose(inverse(mat3(pc.model))) * inNormal;
}
