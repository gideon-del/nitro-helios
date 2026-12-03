#ifndef COMMON_COLOR_GLSL
#define COMMON_COLOR_GLSL

float luma(vec3 c) { return dot(c, vec3(0.2126, 0.7152, 0.0722)); }   // Rec. 709, linear RGB

#endif