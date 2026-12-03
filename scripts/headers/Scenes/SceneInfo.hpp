#pragma once

#include "../Hittables/Hittable.cuh"
#include "../Camera/Camera.hpp"

#include <vector>

namespace Scenes{

    struct SceneInfo{
        std::vector<Raytracer::Hittable> shapeList;
        ViewportInfo viewport;
        Camera camera;
    };

}
