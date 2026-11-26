#pragma once

#include "../Hittables/Hittable.cuh"
#include "../Camera/Camera.hpp"

#include <vector>


namespace Scenes{

    enum SceneList{
        BVHTEST,
        BUNNYMIRROR,
        BALLMOVE
    };

    struct SceneInfo{
        Camera camera;
        std::vector<Raytracer::Hittable> shapeList;
        ViewportInfo viewport;
    };

    SceneInfo LoadScene(SceneList scene);
    void advanceSceneFrame(SceneList scene, SceneInfo& sceneInfo, float deltaTime);

}
