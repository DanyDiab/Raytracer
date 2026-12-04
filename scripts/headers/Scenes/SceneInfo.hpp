#pragma once

#include "../Hittables/Hittable.cuh"
#include "../Camera/Camera.hpp"

#include <cstddef>
#include <vector>
#include <glm/vec3.hpp>

namespace Scenes{

    struct SceneInfo{
        std::vector<Raytracer::Hittable> shapeList;
        ViewportInfo viewport;
        Camera camera;
        std::size_t animatedMeshStartIndex = 0;
        std::size_t animatedMeshCount = 0;
        glm::vec3 animatedMeshPivot{0.0f};
    };

}
