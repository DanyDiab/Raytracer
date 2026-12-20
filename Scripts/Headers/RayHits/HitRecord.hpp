#pragma once

#include "../Materials/Material.hpp"
#include <glm/ext/vector_float3.hpp>
#include <glm/ext/vector_float2.hpp>

namespace Raytracer{

    class Ray;
    class Hittable;


    struct HitRecord{
        float hitDistance;
        int matIndex;
        glm::vec3 normal;
        glm::vec2 uv;

        // Triangle-only coordinates; ignored for other hittable types.
        glm::vec3 barycentric;

        bool hasBarycentrics;
    };
};
