#pragma once

#include "../Hittables/Hittable.cuh"
#include "../Hittables/BVH.cuh"
#include <cuda_runtime.h>
#include <curand_kernel.h>
#include <vector>

struct HostMemory {
    std::vector<cudaArray_t> textureArrays;
    std::vector<cudaTextureObject_t> textureObjects;
};

struct GPUMemory{
    Raytracer::Hittable* primitives = nullptr;
    Raytracer::Material* materialTable = nullptr;
    cudaTextureObject_t* textures = nullptr;
    glm::vec3* colors = nullptr;
    curandState_t* prngStates = nullptr;
    BVH::BVHNode* nodes = nullptr;
    HostMemory hostMemory;
};
