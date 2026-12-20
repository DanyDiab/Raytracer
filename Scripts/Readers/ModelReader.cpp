#include "../headers/Readers/ModelReader.hpp"
#include "../headers/Scenes/ScenePrimitives.hpp"
#include "Hittable.cuh"
#include "Ray.cuh"

#include <cctype>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace {
enum class ModelFileType {
    Obj,
    Gltf,
    Glb,
    Unsupported,
};

ModelFileType GetModelFileType(std::string extension) {
    for (char& character : extension) {
        character = static_cast<char>(
            std::tolower(static_cast<unsigned char>(character))
        );
    }

    if (extension == ".obj") {
        return ModelFileType::Obj;
    }
    if (extension == ".gltf") {
        return ModelFileType::Gltf;
    }
    if (extension == ".glb") {
        return ModelFileType::Glb;
    }
    return ModelFileType::Unsupported;
}
}

Scenes::ScenePrimitives FileOps::ModelReader::ReadModel(const std::string& filePath) {
    switch (GetModelFileType(std::filesystem::path(filePath).extension().string())) {
        case ModelFileType::Obj:{
                Scenes::ScenePrimitives sp;
                sp.shapeList = ReadInObj(filePath);
                return sp;
            }
        case ModelFileType::Gltf:
        case ModelFileType::Glb:
            return ReadInGltf(filePath);
        case ModelFileType::Unsupported:
            std::cerr << "Unsupported model file extension: " << filePath << '\n';
            return {};
    }

    return {};
}
