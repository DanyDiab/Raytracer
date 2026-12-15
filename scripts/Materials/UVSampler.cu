#include "../headers/Materials/UVSampler.cuh"

#include <cuda_runtime.h>
#include <glm/ext/vector_float2.hpp>
#include <glm/ext/vector_float3.hpp>

__device__ glm::vec2 sampleUV(glm::vec3 barcycentric, glm::vec2 uv1, glm::vec2 uv2, glm::vec2 uv3){
    float x = (uv1.x * barcycentric.x) + (uv2.x * barcycentric.y) + (uv3.x * barcycentric.z);
    float y = (uv1.y * barcycentric.x) + (uv2.y * barcycentric.y) + (uv3.y * barcycentric.z);

    glm::vec2 finalUV{x,y};

    return finalUV;
}
