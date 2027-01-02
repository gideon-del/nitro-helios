#version 450

layout(location = 0) in vec2 vUV;
layout(location = 1) in vec4 vColor;

layout(location = 0) out vec4 outColor;

layout(set =0, binding =0) uniform sampler2D sourceTex;

void main(){
    vec4 color = texture(sourceTex, vUV) * vColor;

    outColor = vec4(color.rgb * color.a, color.a);
}