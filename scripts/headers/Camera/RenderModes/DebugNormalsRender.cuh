#pragma once

#include <cuda_runtime.h>
#include <glm/vec3.hpp>

#include "../../RayHits/Ray.cuh"
#include "../../Hittables/BVH.cuh"
#include "../../Hittables/Hittable.cuh"
#include "../../Materials/Material.hpp"

__device__ glm::vec3 DebugNormalsShade(
    const Raytracer::Ray& ray,
    BVH::BVHNode* nodes,
    Raytracer::Hittable* primitives,
    Raytracer::Material* materialTable,
    glm::vec3 skyColor
);
