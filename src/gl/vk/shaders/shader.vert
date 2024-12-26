#version 450

// shader.vert
// ~~~~~~~~~~~
// The vertex shader receives the vertex data from the vertex buffer


// The vertex shader receives the vertex data from the vertex buffer
layout(location = 0) out vec3 fragColor;

// FIXME: this is temporary
// FIXME: and it's used to forcefully draw a triangle
// without using a vertex buffer
// FIXME: this will be removed in the future
vec2 positions[3] = vec2[](
    vec2(0.0, -0.5),
    vec2(0.5, 0.5),
    vec2(-0.5, 0.5)
);

vec3 colors[3] = vec3[](
    vec3(1.0, 0.0, 0.0),
    vec3(0.0, 1.0, 0.0),
    vec3(0.0, 0.0, 1.0)
);

// The entry point for the vertex shader
void main() {
    // gl_VertexIndex is a built-in variable that holds the index of the vertex
    gl_Position = vec4(positions[gl_VertexIndex], 0.0, 1.0);

    // Pass the color to the fragment shader
    fragColor = colors[gl_VertexIndex];
}
