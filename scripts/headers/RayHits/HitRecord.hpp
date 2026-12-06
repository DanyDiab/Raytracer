#pragma once

#include "../Materials/Material.hpp"
#include <glm/ext/vector_float3.hpp>

namespace Raytracer{

    class Ray;
    class Hittable;


    struct HitRecord{
        float hitDistance;
        int matIndex;
        glm::vec3 normal;
    };
};
