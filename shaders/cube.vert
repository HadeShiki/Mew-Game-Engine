#version 450
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec4 inColor;

layout(set = 0, binding = 0) uniform UniformBuffer {
    mat4 mvp;
} ubo;

layout(location = 0) out vec4 outColor;

void main() {
    gl_Position = ubo.mvp * vec4(inPosition, 1.0);
    outColor = inColor;
}