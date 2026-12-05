#version 450
#extension GL_GOOGLE_include_directive : require
#include "color.glsl"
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
layout(set=0,binding=3) uniform ColorGradeUBO {
  vec4 lift;
  vec4 gain;
  vec4 gamma;
  float saturation;
  float temperature;
  float tint;
  float contrast;
} colorGrade;


vec3 reinhard(vec3 color) {
    return (color) / (color + vec3(1.0));
}

vec3 acesApprox(vec3 color) {
    float a = 2.51, b = 0.03, c = 2.43, d = 0.59, e = 0.14;
    return clamp((color*(a*color+b))/(color*(c*color+d)+e), 0.0, 1.0);
}

vec3 tonemap(vec3 c, uint mode) {
   switch(mode) {
        case 1:
          return reinhard(c);
         
        case 2:
          return acesApprox(c);
         
        default:
          return clamp(c, 0.0, 1.0);  
        
    };
}

vec3 whiteBalance(vec3 c, float temperature, float tint) {
  vec3 gains = vec3 (
    1.0 + 0.2 * temperature,
    1.0 + 0.2 * tint,
    1.0 - 0.2 * temperature
  );

  return c * gains / luma(gains);
}

vec3 log2Contrast(vec3 c, float contrast) {
  const float pivot = log2(0.18);

  vec3 l = log2(max(c, 1e-5));
  l = (l - pivot) * contrast + pivot;
  return exp2(l);
}


 void main() {
    vec3 hdr = texture(hdrTexture, fragUV).rgb;
    vec3 bloom = texture(bloomTexture, fragUV).rgb;
  

    vec3 c = mix(hdr, bloom, pc.strength);

    
c *= pc.exposure * texelFetch(exposureTex, ivec2(0), 0).r;
c = whiteBalance(c, colorGrade.temperature, colorGrade.tint);
c = log2Contrast(c, colorGrade.contrast);
c = mix(vec3(luma(c)), c, colorGrade.saturation);
 c = max(c, 0.0);   
 c = tonemap(c, pc.mode); 
 c = pow(
 max( c * colorGrade.gain.rgb +  colorGrade.lift.rgb * (1.0 - c), 0.0),
  (1.0 /max(colorGrade.gamma.rgb, vec3(0.01)))
 );
   
    outColor = vec4(c,1.0);
 }