#pragma once

#include "../Camera/Camera.hpp"
#include "ScenePrimitives.hpp"

#include <cstddef>
#include <glm/vec3.hpp>

namespace Scenes{

    struct SceneInfo{
        ScenePrimitives primitives;

        ViewportInfo viewport;
        Camera camera;

        std::size_t animatedMeshStartIndex = 0;
        std::size_t animatedMeshCount = 0;
        glm::vec3 animatedMeshPivot{0.0f};
    };

}
