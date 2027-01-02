#version 450
layout(location =0) in vec2 fragUV;
layout(location =0) out vec4 outColor;

void main() {
float alpha = 0.3;
    outColor = vec4(vec3(1.0, 0.4, 0.0) * alpha, alpha);
}