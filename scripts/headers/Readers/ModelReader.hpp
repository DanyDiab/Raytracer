#pragma once

#include "../Hittables/Triangle.cuh"

#include <string>
#include <vector>

namespace FileOps {
    class ModelReader final {
    public:
        static std::vector<Raytracer::Triangle> ReadModel(const std::string& filePath);

    private:
        // no constructor
        ModelReader() = delete;

        static std::vector<Raytracer::Triangle> ReadInObj(const std::string& filePath);
        static std::vector<Raytracer::Triangle> ReadInGltf(const std::string& filePath);
    };
}
