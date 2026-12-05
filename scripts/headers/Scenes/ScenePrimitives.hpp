#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>
#include "../Hittables/Material.hpp"
#include "../Hittables/Hittable.cuh"

namespace Scenes{
    struct ScenePrimitives{
        std::vector<Raytracer::Hittable> shapeList;
        std::vector<Raytracer::Material> materialTable;

        std::uint16_t addMaterial(const Raytracer::Material& material) {
            if (materialTable.size() > std::numeric_limits<std::uint16_t>::max()) {
                throw std::length_error("Scene material table exceeds Hittable material-index capacity");
            }

            materialTable.push_back(material);
            return static_cast<std::uint16_t>(materialTable.size() - 1);
        }
    };
}
