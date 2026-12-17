#ifndef NITRO_RANDOM_GLSL
#define NITRO_RANDOM_GLSL

const float PI = 3.14159265358979323846;
const float TWO_PI = 6.28318530717958647692;
const float HALF_PI = 1.57079632679489661923;



uint pcgHash(uint v) {
    uint state = v * 747796405u + 2891336453u;
    uint word  = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}


float toUnitFloat(uint h) {
    return float(h >> 8u)  * (1.0 / 16777216.0);
}

float rand01(uint seed, uint offset) {
     return toUnitFloat(pcgHash(seed + offset));
}
#endif