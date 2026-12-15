#version 450
#extension GL_GOOGLE_include_directive : require
#include "particle.glsl"
#include "depth-utils.glsl"

layout(location = 0) in vec2 fragUV;
layout(location = 1) in vec4 fragColor;
layout(location = 2) flat in uint fragMode;
layout(location = 3) flat in float fragSoftDistance;

layout(location = 0) out vec4 outColor;

layout(set=0, binding=0) uniform Camera {
 mat4 view;
 mat4 proj;
 vec4 params;
} cam;


layout(set=0, binding=4) uniform sampler2D depthTex;

void main() {
    
    float fall;

    if(fragMode ==  PARTICLE_RENDER_VELOCITY_STRETCHED){
     float across = abs(fragUV.y * 2.0 - 1.0);
     float core = 1.0 - smoothstep(0.0,1.0, across);
     float along = fragUV.x;
     float tip   = 1.0 - smoothstep(0.85, 1.0, along);
     fall = core * along * along * tip;
    }else {
    float d = length(fragUV * 2.0 - 1.0);
     fall = 1.0 - smoothstep(0.0, 1.0,d);
    }
    
    float sceneLin = linearizeDepth(texelFetch(depthTex, ivec2(gl_FragCoord.xy), 0).r, cam.params.x, cam.params.y);
    float particleLin =linearizeDepth(gl_FragCoord.z, cam.params.x,cam.params.y);

   float fade = (fragSoftDistance > 0.0)
           ? clamp((sceneLin - particleLin) / fragSoftDistance, 0.0, 1.0)
           : 1.0;

outColor = vec4(fragColor.rgb * fragColor.a * fall * fade, 0);

}