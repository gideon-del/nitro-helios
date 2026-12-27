#version 450

layout(location =0) in vec2 fragUV;
layout(location =0) out vec4 outColor;

layout(set =0, binding =0) uniform sampler2D depthTex;
layout(push_constant) uniform PushConstant {
  mat4 invViewProj;
  vec4 color;
  vec2 mouse;
  float radius;
  float width;
} pc;


vec3 reconstructPosition(vec2 uv, float depth, mat4 invViewProj) {
 vec4 clipPos = vec4(uv * 2.0 - 1.0, depth, 1.0);
 vec4 worldPos = invViewProj * clipPos;
 return worldPos.xyz /worldPos.w;
}



void main() {
    ivec2 mousePixel = ivec2(pc.mouse);

    float mouseDepth = texelFetch(depthTex, mousePixel, 0).r;
    vec2 mouseUV =  (vec2(mousePixel)+0.5) / vec2(textureSize(depthTex, 0));
    vec3 center =   reconstructPosition(mouseUV, mouseDepth, pc.invViewProj);
    

    float depth = texelFetch(depthTex, ivec2(gl_FragCoord.xy), 0).r;
    vec3 worldPos = reconstructPosition(fragUV, depth, pc.invViewProj);
    float dist = distance(worldPos, center);
    
   float aa = min(fwidth(dist), pc.width);
    if (depth >= 1.0  || mouseDepth >= 1.0)
        discard;

    float d = abs(dist - (pc.radius + pc.width * 0.5)) - pc.width*0.5;

  float alpha =1.0 - smoothstep(-aa*0.5, aa*0.5, d);

  if(alpha <= 0.0) discard;
  outColor = vec4(pc.color.rgb * alpha, alpha);


}
