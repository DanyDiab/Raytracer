#pragma once

#include <curand_kernel.h>
#include <cuda_runtime.h>
#include <glm/vec3.hpp>

#include "../../RayHits/Ray.cuh"
#include "../../Hittables/BVH.cuh"
#include "../../Hittables/Hittable.cuh"
#include "../../Materials/Material.hpp"

__device__ glm::vec3 PBRShade(
    const Raytracer::Ray& ray,
    curandState_t* prngState,
    BVH::BVHNode* nodes,
    Raytracer::Hittable* primitives,
    Raytracer::Material* materialTable,
    cudaTextureObject_t* textures,
    glm::vec3 skyColor,
    int maxBounces
);
