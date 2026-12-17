#ifndef SCENE_TYPES_GLSL
#define SCENE_TYPES_GLSL
#define INVALID_TEXTURE_INDEX  0xFFFFFFFFu
#define INVALID_MATERIAL_INDEX 0xFFFFFFFFu


struct MeshLOD {
    uint indexOffset;
    uint indexCount;
    float screenThreshold;
     float _pad;
};

struct MeshDescriptor {
 uint vertexOffset;
    uint indexOffset;
    uint indexCount;
    float _pad1;
    vec3 aabbMin;
    float boundingSphereRadius;
    vec3 aabbMax;
    float _pad2;
    MeshLOD lods[4];
       
};

   struct MeshInstance
    {
        uint meshId;
        uint materialId;
         float pads[2];
        mat4 modelTransform;
        mat4 normalTransform;           
    };

    struct MaterialTextures
    {
        uint albedo ;
        uint normalMap ;
        uint metallicRoughness ;
        uint occlusionMap ;
        uint emissive ;
      
    };

    struct MaterialParameters
    {

        vec4 albedo;
        vec4  emissive;
        float metallic;
        float roughness;
    };

  struct Material
    {
        MaterialTextures textures;
        MaterialParameters parameters;
    };
#endif