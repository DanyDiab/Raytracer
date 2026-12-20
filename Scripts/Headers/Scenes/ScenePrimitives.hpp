#pragma once

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>
#include "../Materials/Material.hpp"
#include "../Hittables/Hittable.cuh"
#include "../Materials/Texture.hpp"

namespace Scenes{
    struct ScenePrimitives{
        std::vector<Raytracer::Hittable> shapeList;
        std::vector<Raytracer::Material> materialTable;
        std::vector<Raytracer::TextureImage> imageTable;
        std::vector<Raytracer::Texture> textureTable;

        std::uint16_t addMaterial(const Raytracer::Material& material) {
            if (materialTable.size() > std::numeric_limits<std::uint16_t>::max()) {
                throw std::length_error("Scene material table exceeds Hittable material-index capacity");
            }

            materialTable.push_back(material);
            return static_cast<std::uint16_t>(materialTable.size() - 1);
        }
    };
}
