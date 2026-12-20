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

        bool cameraOrbitEnabled = false;
        glm::vec3 cameraOrbitTarget{0.0f};
        glm::vec3 cameraOrbitLookTarget{0.0f};
        float cameraOrbitRadius = 0.0f;
        float cameraOrbitHeight = 0.0f;
        float cameraOrbitAngleRadians = 0.0f;
        float cameraOrbitDegreesPerSecond = 0.0f;

        float exposure = 1.0f;
    };

}
