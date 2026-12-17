#version 450
#extension GL_GOOGLE_include_directive : require
#include "scene-types.glsl"
layout(location =0) in vec3 aPos;


layout(std430, set=0, binding=0) readonly buffer MeshInstanceBuffer {
 MeshInstance meshInstances[];
}; 

layout(push_constant) uniform PushConstant {
    mat4 viewProj;
} pc;

void main() {
 gl_Position = pc.viewProj * meshInstances[gl_InstanceIndex].modelTransform * vec4(aPos,1.0);   
}

