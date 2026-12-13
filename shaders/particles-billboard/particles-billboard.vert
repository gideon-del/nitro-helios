#version 450
#extension GL_GOOGLE_include_directive : require
#include "particle.glsl"

layout(location = 0) out vec2 fragUV;
layout(location = 1) out vec4 fragColor;


layout(set=0, binding=0) uniform Camera {
 mat4 view;
 mat4 proj;
} cam;

layout(set =0, binding=1,std430)readonly buffer AliveListBuffer {
    uint aliveList[];
};
layout(set =0, binding=2,std430)readonly buffer EmitterBuffer {
    Emitter emitters[];
};
layout(set =0, binding=3,std430)readonly buffer ParticleBuffer {
    Particle particles[];
};


void main(){
     vec2 offsets[6] = vec2[](
    vec2(-1,-1), vec2(1,-1), vec2(-1,1),
    vec2(1,-1),  vec2(1,1),  vec2(-1,1)
);
vec2 corner = offsets[gl_VertexIndex];
uint aliveIdx = gl_InstanceIndex;
Particle p = particles[aliveList[aliveIdx]];
Emitter emitter = emitters[p.emitterId];
float t  = p.age / p.lifetime;
float size = mix(emitter.startSize, emitter.endSize, t);
vec4 color = mix(emitter.startColor, emitter.endColor, t);

vec4 viewPos = cam.view * vec4(p.position, 1.0);

viewPos.xy += corner * size;

gl_Position = cam.proj * viewPos;

fragUV = (corner * 0.5 + 0.5);
fragColor = color;

}