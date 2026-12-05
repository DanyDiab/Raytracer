#pragma once

#include "../Hittables/Hittable.cuh"
#include "../Hittables/BVH.cuh"
#include <curand_kernel.h>

struct GPUMemory{
    Raytracer::Hittable* primitives;
    Raytracer::Material* materialTable;
    glm::vec3* colors;
    curandState_t* prngStates;
    BVH::BVHNode* nodes;
};
