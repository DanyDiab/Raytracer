#pragma once

#include "AABB.cuh"
#include "BVH.cuh"
#include "CameraRayGenerationInfo.hpp"
#include "Sphere.cuh"
#include "Triangle.cuh"

#include <curand_kernel.h>

#include <vector>

namespace Testing::CudaTest {

bool DeviceAvailable() noexcept;

float AabbRayDistance(const BVH::AABB& aabb, const Raytracer::Ray& ray);

float TriangleRayDistance(
    const Raytracer::Triangle& triangle,
    const Raytracer::Ray& ray,
    Raytracer::BACoords& barycentric
);

float SphereRayDistance(const Raytracer::Sphere& sphere, const Raytracer::Ray& ray);

Raytracer::HitRecord TraceBvh(
    const BVH::BVH& bvh,
    const Raytracer::Ray& ray,
    const std::vector<Raytracer::Material>& materials
);

Raytracer::HitRecord TraceBruteForce(
    const std::vector<Raytracer::Hittable>& primitives,
    const Raytracer::Ray& ray
);

Raytracer::Ray CameraRayForPixel(const CameraRayGenerationInfo& camInfo, int index);

} // namespace Testing::CudaTest
