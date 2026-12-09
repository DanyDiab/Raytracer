#pragma once

#include "../RayHits/Ray.cuh"
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>

namespace Raytracer{
    struct Triangle{
        glm::vec3 p1;
        glm::vec3 p2;
        glm::vec3 p3;

        glm::vec3 p1Normal;
        glm::vec3 p2Normal;
        glm::vec3 p3Normal;

        glm::vec2 uv1;
        glm::vec2 uv2;
        glm::vec2 uv3;

        bool hasUVs;
    };

    // barycentric
    struct BACoords{
        float bA;
        float bB;
        float bC;
    };
}


__device__ float TriangleRayCollide(
    const Raytracer::Triangle triangle,
    const Raytracer::Ray ray,
    Raytracer::BACoords& barycentric
);

__device__ glm::vec3 TriangleNormal(
    const Raytracer::Triangle triangle,
    const Raytracer::Ray ray,
    const float distance,
    const glm::vec3& barycentric
);
