#ifndef BRDF_GLSL
#define BRDF_GLSL

const float PI = 3.14159265358979323846;
const float TWO_PI = 6.28318530717958647692;
const float HALF_PI = 1.57079632679489661923;

float distributionGGX(vec3 N, vec3 H, float roughness) {
float a = roughness * roughness;
float a2 = a*a;
float NdotH = max(dot(N,H), 0.0);
float NdotH2 = NdotH * NdotH;
float denom = (NdotH2 * (a2 - 1.0) + 1.0);
denom = PI * denom * denom;

return a2/max(denom, 0.00001);
}

vec3 fresnelSchlick(vec3 Fo, float cosTheta) {
  return Fo + (1.0 -Fo) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float geometrySchlickGGX(float NdotV, float roughness) {
  float r = roughness + 1.0;
  float k = (r*r)/8.0;
  return NdotV / (NdotV * (1.0 - k) + k);
}

float geometrySmith(vec3 N, vec3 L, vec3 V, float roughness) {
float ggx_V =geometrySchlickGGX(max(dot(N,V), 0.0), roughness);
float ggx_L =geometrySchlickGGX(max(dot(N,L), 0.0), roughness);

return ggx_L * ggx_V;
}


vec3 evaluateDirect(vec3 N, vec3 V, vec3 L, vec3 radiance,
                    vec3 albedo, float metallic, float roughness, vec3 F0) {
    vec3  H     = normalize(L + V);
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);

    float D = distributionGGX(N, H, roughness);
    float G = geometrySmith(N, L, V, roughness);
    vec3  F = fresnelSchlick(F0, max(dot(H, V), 0.0));

    vec3 specular = (D * F * G) / max(4.0 * NdotL * NdotV, 1e-4);
    vec3 kD       = (1.0 - F) * (1.0 - metallic);
    return (kD * albedo / PI + specular) * radiance * NdotL;
}


#endif