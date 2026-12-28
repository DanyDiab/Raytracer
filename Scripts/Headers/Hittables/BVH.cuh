#pragma once


#include "Hittable.cuh"
#include "AABB.cuh"
#include "../Materials/Material.hpp"
#include <vector>

namespace BVH{
    struct BVHNode{
        // set to -1 if a leaf
        int childStart{-1};
        BVH::AABB aabb;
        // this is set if its a leaf, otherwise -1
        int shapeIndex;

        __device__ __host__ BVHNode() = default;
        __device__ __host__ ~BVHNode() = default;
    };

    struct BVHIntersectCount{
        int* AABBIntersectCount = nullptr;
        int* primIntersectCount = nullptr;
    };

    class BVH {
        public:
            BVH(std::vector<Raytracer::Hittable> shapes);
            std::vector<BVHNode> nodes;
            std::vector<Raytracer::Hittable> primitives;

        private:
            void constructBVHRecur(int nodeIndex, std::vector<Raytracer::Hittable>& shapes);

    };

    // NOTE that this parameter is the GPU Memory nodes
    __device__ Raytracer::HitRecord trace(
        const Raytracer::Ray ray,
        const BVHNode* nodes,
        const Raytracer::Hittable* primitives,
        const Raytracer::Material* matTable,
        BVHIntersectCount* counter = nullptr
    );

}
