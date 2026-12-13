#version 450

layout(location = 0) in vec2 fragUV;
layout(location = 1) in vec4 fragColor;

layout(location = 0) out vec4 outColor;


void main() {
    
    float d = length(fragUV * 2.0 - 1.0);
    float fall = 1.0 - smoothstep(0.0, 1.0,d);
    outColor = vec4(fragColor.rgb * fragColor.a *fall, 0);

}