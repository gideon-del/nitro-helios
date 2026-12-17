#ifndef DEPTH_UTILS_GLSL
#define DEPTH_UTILS_GLSL

float linearizeDepth(float depthNDC, float near, float far) {
return (near * far) / (far - depthNDC * (far - near));
}

#endif