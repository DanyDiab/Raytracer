#pragma once

#include <cuda_runtime.h>
#include "../RayHits/HitRecord.hpp"
#include "../RayHits/Ray.cuh"
#include "../Materials/Material.hpp"
#include "../Hittables/Sphere.cuh"
#include "../Hittables/Triangle.cuh"


namespace Raytracer{
    enum ShapeType{
        SHAPE_SPHERE,
        SHAPE_TRIANGLE
    };

    union Geometry{
        Sphere sphere;
        Triangle triangle;
    };

    class Hittable{
        public:
            uint16_t materialIndex;
            Geometry shape;
            ShapeType shapeType;

            __host__ __device__ Hittable() = default;
            __host__ __device__ Hittable(Sphere sphere);
            __host__ __device__ Hittable(Triangle triangle);

            __host__ __device__ ~Hittable() = default;


            __device__  Raytracer::HitRecord rayCollide(const Raytracer::Ray ray) const;
            __device__ glm::vec3 getShapeNormal(
                const float distance,
                const Raytracer::Ray& ray,
                const glm::vec3& barycentric
            ) const;

        private:
    };
}
