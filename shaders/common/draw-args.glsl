#ifndef DRAW_ARGS_GLSL
#define DRAW_ARGS_GLSL

 struct DrawIndirectArgs
    {
        uint vertexCount;
        uint instanceCount;
        uint firstVertex;
        uint firstInstance;
    };


    struct DrawIndexedIndirectArgs
    {
        uint indexCount;
        uint instanceCount;
        uint firstIndex;
        int vertexOffset;
        uint firstInstance;
    };


     struct DispatchIndirectArgs
    {
        uint x;
        uint y;
        uint z;
    };
#endif