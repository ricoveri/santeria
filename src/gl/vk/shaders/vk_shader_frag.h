#ifndef AP_VK_SHADER_FRAG_H
#define AP_VK_SHADER_FRAG_H
#define AP_VK_SHADER_FRAG \
"#version 450\n" \
"layout(location = 0) in vec3 fragColor;" \
"layout(location = 0) out vec4 outColor;" \
"void main() {" \
"outColor = vec4(fragColor, 1.0);" \
"}"
#endif // AP_VK_SHADER_FRAG_H
