#version 450
#extension GL_GOOGLE_include_directive : require
#include "particle.glsl"


layout(location = 0) in vec2 fragUV;
layout(location = 1) in vec4 fragColor;
layout(location = 2) flat in uint fragMode;

layout(location = 0) out vec4 outColor;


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
    
    outColor = vec4(fragColor.rgb * fragColor.a *fall, 0);

}