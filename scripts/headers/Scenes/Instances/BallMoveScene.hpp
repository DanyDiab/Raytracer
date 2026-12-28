#pragma once

#include "../SceneLoader.hpp"

Scenes::SceneInfo LoadBallMoveScene();

// should this be some sort of common scene functionality
// maybe this could be some sort of interface or something idk, would like a contract for every scene to contain an init, an advance scene, cleanup etc...

void advanceBallScene(Scenes::SceneInfo& sceneInfo, float dt);
