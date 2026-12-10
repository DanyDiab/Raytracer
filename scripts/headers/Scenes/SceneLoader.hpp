#pragma once

#include "./SceneInfo.hpp"

#include <vector>


namespace Scenes{

    enum SceneList{
        BVHTEST,
        BUNNYMIRROR,
        BALLMOVE,
        BUNNYROTATE,
        CORNELLBOXTEST,
        MODELCORNELLBOX,
        STANDALONEMODEL,
        LIMINALJUMPSCARE,
        INTERROGATIONROOM
    };

    SceneInfo LoadScene(SceneList scene);
    void advanceSceneFrame(SceneList scene, SceneInfo& sceneInfo, float deltaTime);

}
