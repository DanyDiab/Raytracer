#pragma once

#include "Hittable.cuh"
#include "Plane.cuh"
#include <vector>

namespace BVH{
    struct Bounds{
        glm::vec3 min;
        glm::vec3 max;
    };

    struct Slab{
        Raytracer::Plane plane1;
        Raytracer::Plane plane2;
    };

    class AABB{
        public:
            Bounds bounds;
            __host__ __device__ AABB() = default;
            __host__ __device__ ~AABB() = default;

            AABB(const std::vector<Raytracer::Hittable> hittables);
            __device__ const float RayCollide(const Raytracer::Ray ray);
            glm::vec3 getLongestAxis();
        private:
            void CreateSlabs(BVH::Bounds& bounds);

            Slab xSlab;
            Slab ySlab;
            Slab zSlab;
    };
}
