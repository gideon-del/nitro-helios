#ifndef TILE_LIGHTS_GLSL
#define TILE_LIGHTS_GLSL

const uint MAX_LIGHTS_PER_TILE = 256u;
const uint TILE_SIZE = 16u;

struct PointLight {
    vec4  position;
    vec4  color;
    float radius;
    float intensity;
};

#endif