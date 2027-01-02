#version 450
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec4 aColor;

layout(location = 0) out vec2 vUV;
layout(location = 1) out vec4 vColor;

layout(push_constant) uniform PushConstant {
    vec2 translate;
    vec2 scale;
} pc;


vec3 toLinear(vec3 c)
{
    return mix(c / 12.92,
               pow((c + 0.055) / 1.055, vec3(2.4)),
               greaterThan(c, vec3(0.04045)));
}

void main() {
    vColor =  vec4(toLinear(aColor.rgb), aColor.a);
    vUV = aUV;

    gl_Position = vec4(aPos * pc.scale + pc.translate, 0, 1);
}