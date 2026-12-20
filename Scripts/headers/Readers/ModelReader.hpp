#pragma once

#include "../Hittables/Triangle.cuh"
#include "../Scenes/ScenePrimitives.hpp"
#include "Hittable.cuh"

#include <string>
#include <vector>

namespace FileOps {
    class ModelReader final {
    public:
        static Scenes::ScenePrimitives ReadModel(const std::string& filePath);

    private:
        // no constructor
        ModelReader() = delete;

        static std::vector<Raytracer::Hittable> ReadInObj(const std::string& filePath);
        static Scenes::ScenePrimitives ReadInGltf(const std::string& filePath);
    };
}
