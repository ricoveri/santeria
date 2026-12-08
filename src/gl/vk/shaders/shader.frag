#version 450

// shader.frag
// ------------
// Fragment shader
// This shader is responsible for rendering the color of the fragment

// Input from the vertex shader
// (see src/gl/vk/shaders/shader.vert)
layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec3 fragWorldPos;
layout(location = 2) in vec3 fragWorldNormal;

// The light of the frame (see snVkLightUBO in src/gl/vk/vk_uniform.h; the
// layout must match it byte for byte). type 0 means no light, 1 a spot light.
layout(std140, set = 0, binding = 0) uniform Light {
    vec3 position;
    int type;
    vec3 direction;
    float range;
    vec3 color;
    float intensity;
    vec3 ambient;
    float pad0;
    float cosInner;
    float cosOuter;
} light;

// Output color
// This is the final color of the fragment
layout(location = 0) out vec4 outColor;

// Main function
void main() {
    // No light: the ambient term alone, which is 1 by default (vertex color)
    vec3 lit = light.ambient;

    if (light.type == 1) {
        vec3 normal = normalize(fragWorldNormal);
        vec3 toLight = light.position - fragWorldPos;
        float dist = length(toLight);
        vec3 lightDir = toLight / dist;

        // Lambert: surfaces facing the light get more of it
        float diffuse = max(dot(normal, lightDir), 0.0);

        // Cone: 1 inside the inner angle, 0 outside the outer one
        float cone = smoothstep(light.cosOuter, light.cosInner,
                                dot(-lightDir, light.direction));

        // Falloff: 1 at the light, 0 at range, smoothly
        float falloff = clamp(1.0 - dist / light.range, 0.0, 1.0);
        falloff = falloff * falloff;

        lit += light.color * light.intensity * diffuse * cone * falloff;
    }

    outColor = vec4(fragColor * lit, 1.0);
}
