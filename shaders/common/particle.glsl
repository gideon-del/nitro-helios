#ifndef PARTICLE_GLSL
#define PARTICLE_GLSL
#include "random.glsl"
const uint PARTICLE_RENDER_BILLBOARD          = 0u;
const uint PARTICLE_RENDER_VELOCITY_STRETCHED = 1u;

 struct Emitter
{
    vec4 position;
    vec4 direction;
    vec4 startColor;
    vec4 endColor;
    vec4 gravity;
    vec4 wind;
    vec4 spawnAreaExtent;

    float startSize;
    float endSize;
    float initialSpeed;
    float speedVariance;

    float cosSpread;
    float minLifetime;
    float maxLifetime;
    float velocityRetention;

    float swayAmplitude;
    float swayFrequency;
    uint  spawnCount;
    uint  renderMode;
    float  stretchFactor;
    float softDistance;
};


 struct Particle
{
      vec3 position;
        float age;
       vec3 velocity;
        float lifetime;
        uint emitterId;
        uint seed;
       float _pad0;
       float _pad1; 
};

 struct ParticleCounters
    {
        uint aliveCountIn;
        uint aliveCountOut;
        uint deadCount;
        uint _pads;
    };

  struct ParticleStats
    {
        uint alive;
        uint dead;
        uint capacity;
    };

   

#endif