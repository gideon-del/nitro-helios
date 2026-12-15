#version 450
#extension GL_GOOGLE_include_directive : require
#include "particle.glsl"

layout(location = 0) out vec2 fragUV;
layout(location = 1) out vec4 fragColor;
layout(location = 2) flat out uint fragMode;
layout(location = 3) flat out float fragSoftDistance;

layout(set=0, binding=0) uniform Camera {
 mat4 view;
 mat4 proj;
 vec4 params;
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


vec2 offset = corner * size;
if(emitter.renderMode == PARTICLE_RENDER_VELOCITY_STRETCHED) {
    vec3 vView = mat3(cam.view) * p.velocity;
    vec2 vPlane = vView.xy;
   

      float speed = length(vPlane);

      if(speed > 1e-3) {
         vec2 axisU = vPlane / speed;
    vec2 axisV = vec2(-axisU.y, axisU.x);
 float len = size  + speed * emitter.stretchFactor;
  offset = axisU * (corner.x * len + size - len) + axisV * (corner.y * size);
      }
   
}
vec4 color = mix(emitter.startColor, emitter.endColor, t);
float phase =TWO_PI * rand01(p.seed, 7u);
float dirAng = TWO_PI * rand01(p.seed, 8u);
vec3  swayDir = vec3(cos(dirAng), 0.0, sin(dirAng));
vec3 sway = swayDir * emitter.swayAmplitude * sin(TWO_PI* emitter.swayFrequency * p.age + phase);

vec4 viewPos = cam.view * vec4(p.position + sway, 1.0);

viewPos.xy +=offset;

gl_Position = cam.proj * viewPos;

fragUV = (corner * 0.5 + 0.5);
fragColor = color;

fragMode = emitter.renderMode;
fragSoftDistance = emitter.softDistance;
}