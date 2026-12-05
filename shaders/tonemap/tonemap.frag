#version 450
layout(location=0) in vec2 fragUV;
layout(location=0) out vec4 outColor;
layout(push_constant) uniform PushConstant {
 float exposure;
 uint mode;
 float strength;
} pc;

layout(set=0,binding=0) uniform sampler2D hdrTexture;
layout(set=0,binding=1) uniform sampler2D bloomTexture;
layout(set=0,binding=2) uniform sampler2D exposureTex;


vec3 reinhard(vec3 color) {
    return (color) / (color + vec3(1.0));
}

vec3 acesApprox(vec3 color) {
    float a = 2.51, b = 0.03, c = 2.43, d = 0.59, e = 0.14;
    return clamp((color*(a*color+b))/(color*(c*color+d)+e), 0.0, 1.0);
}

 void main() {
    vec3 hdr = texture(hdrTexture, fragUV).rgb;
    vec3 bloom = texture(bloomTexture, fragUV).rgb;
  

    vec3 c = mix(hdr, bloom, pc.strength);

    
c *= pc.exposure * texelFetch(exposureTex, ivec2(0), 0).r;
    
    vec3 mapped;
    switch(pc.mode) {
        case 1:
          mapped = reinhard(c);
          break;
        case 2:
          mapped = acesApprox(c);
          break;
        default:
          mapped = clamp(c, 0.0, 1.0);  
        break;
    }
    outColor = vec4(mapped,1.0);
 }