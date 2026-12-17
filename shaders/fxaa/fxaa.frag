#version 450
#extension GL_GOOGLE_include_directive : require
#include "color.glsl"

layout(location = 0) out vec4 outColor;
layout(location = 0) in vec2  fragUV;

const float kSteps[12] = float[](1.0, 1.0, 1.0, 1.0, 1.0, 1.5, 2.0, 2.0, 2.0, 2.0, 4.0, 8.0);
layout(set =0, binding =0) uniform sampler2D ldrTex;
layout(push_constant) uniform PushConstant {
    float edgeThreshold;
    float edgeThresholdMin;
    float subpixelQuality;
} pc;

float lumaSqrt(vec2 uv) {
return sqrt(luma(texture(ldrTex, uv).rgb));
}

void main() {
 vec2 texelSize = 1.0 / vec2(textureSize(ldrTex, 0));  
 float C =lumaSqrt(fragUV);
  

 float N =lumaSqrt(fragUV + vec2(0, texelSize.y) );
 float S = lumaSqrt(fragUV + vec2(0, -texelSize.y));
 float W = lumaSqrt( fragUV + vec2(-texelSize.x,0));
 float E = lumaSqrt(fragUV + vec2(texelSize.x,0));
 
 float minLuma = min(C, min(min(N,S), min(E,W)));
 float maxLuma = max(C, max(max(N,S), max(E,W)));

 float range = maxLuma - minLuma;

 if(range < max(pc.edgeThresholdMin, maxLuma * pc.edgeThreshold)){
    outColor = vec4(texture(ldrTex, fragUV).rgb, 1.0);
    return;
 }
 
  float NW = lumaSqrt(fragUV + vec2(-texelSize.x, texelSize.y));
  float NE = lumaSqrt(fragUV + vec2(texelSize.x, texelSize.y));
  float SW = lumaSqrt(fragUV + vec2(-texelSize.x, -texelSize.y));
  float SE =lumaSqrt(fragUV + vec2(texelSize.x, -texelSize.y));

float horizontal = abs(N + S - 2*C)* 2.0  + abs(NW + SW - 2*W) + abs(NE + SE - 2*E);
float vertical = abs(W + E - 2*C)* 2.0 + abs(NW + NE - 2*N) + abs(SW + SE - 2*S);

bool isHorizontal = horizontal > vertical;

float luma1 = isHorizontal ? S : W;
float luma2 = isHorizontal ? N : E;

float gradient1 = luma1 - C;
float gradient2 = luma2 - C;

bool is1Steepest = abs(gradient1) >= abs(gradient2);
float gradientScaled = 0.25 * max(abs(gradient1), abs(gradient2));
float localAverageLuma = 0.5 * ((is1Steepest ? luma1 : luma2) + C);

float stepLength = isHorizontal ? texelSize.y : texelSize.x;

if(is1Steepest) stepLength = -stepLength;

vec2 uvEdge = fragUV;
if(isHorizontal) uvEdge.y += stepLength * 0.5;
else uvEdge.x += stepLength * 0.5;

vec2 offset = isHorizontal ? vec2(texelSize.x, 0.0): vec2(0.0, texelSize.y);

vec2 uv1 = uvEdge - offset;
vec2 uv2 = uvEdge + offset;

float lumaUV1 = lumaSqrt(uv1) - localAverageLuma;
float lumaUV2 = lumaSqrt(uv2) - localAverageLuma;

bool reached1 = abs(lumaUV1) >= gradientScaled;
bool reached2 = abs(lumaUV2) >= gradientScaled;

for(int i =0; i < 12 && !(reached1 && reached2); i++){
 if(!reached1){
    uv1 -= offset * kSteps[i];
    lumaUV1 = lumaSqrt(uv1) - localAverageLuma;
    reached1 = abs(lumaUV1) >= gradientScaled;
 }

 if(!reached2){
    uv2 += offset * kSteps[i];
    lumaUV2 =   lumaSqrt(uv2) - localAverageLuma;
    reached2 = abs(lumaUV2) >= gradientScaled;

 }
}


float distance1 = isHorizontal ? (fragUV.x - uv1.x) : (fragUV.y - uv1.y);
float distance2 = isHorizontal ? (uv2.x - fragUV.x) : (uv2.y - fragUV.y);

bool isDirectional1 = distance1 < distance2;
float distanceFinal = min(distance1, distance2);
float edgeLength = (distance1 + distance2);

float pixelOffset = -distanceFinal /edgeLength  + 0.5;


bool isLumaCenterSmaller = C < localAverageLuma;
float lumaEnd = isDirectional1 ? lumaUV1 : lumaUV2;
bool correctVariation = (lumaEnd < 0.0) != isLumaCenterSmaller;

float finalOffset = correctVariation ? pixelOffset : 0.0;

float avg = (2.0 * (N + S +W +E) + (NW +NE + SW +SE))/ 12.0;
float sub = clamp(abs((avg-C)/range), 0.0, 1.0);
sub = (-2.0 * sub + 3.0) * sub *sub;
float subPixelOffset = sub * sub * pc.subpixelQuality;

finalOffset = max(finalOffset, subPixelOffset);
vec2 finalUV = fragUV;

if(isHorizontal) finalUV.y += finalOffset * stepLength;
else finalUV.x += finalOffset * stepLength;
outColor = vec4(texture(ldrTex, finalUV).rgb, 1.0);

}