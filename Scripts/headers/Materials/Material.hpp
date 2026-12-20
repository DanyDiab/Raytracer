#pragma once

#include <cstdint>
#include <glm/ext/vector_float3.hpp>

namespace Raytracer{
    struct Material{
        // essentially just color (not really tho)
        glm::vec3 albedo;
        // 1 = fully metallic 0 = diffuse
        float metallic;
        // how much fuzz?
        float roughness;
        //
        glm::vec3 emittedColor;
        float transmission;
        float IOR;
        // Index into the scene texture table; -1 means no base-color texture.
        std::int32_t baseColorTextureIndex = -1;
    };
}
