#pragma once

#include "Hittable.cuh"
#include <vector>

namespace BVH{
    struct Bounds{
        glm::vec3 min;
        glm::vec3 max;
    };

    class AABB{
        public:
            Bounds bounds;
            __host__ __device__ AABB() = default;
            __host__ __device__ ~AABB() = default;

            AABB(const std::vector<Raytracer::Hittable>& hittables);
            __device__ float RayCollide(const Raytracer::Ray ray) const;
            glm::vec3 getLongestAxis();
    };
}
