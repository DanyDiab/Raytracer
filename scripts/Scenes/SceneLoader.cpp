#include "../headers/Scenes/SceneLoader.hpp"
#include "../headers/Scenes/BVHTestScene.hpp"
#include "../headers/Scenes/BunnyMirrorScene.hpp"
#include "../headers/Scenes/BallMoveScene.hpp"
#include "../headers/Scenes/BunnyRotateScene.hpp"
#include "../headers/Scenes/CornellBoxTestScene.hpp"
#include "../headers/Scenes/ModelCornellBoxScene.hpp"

#include "../headers/Hittables/Hittable.cuh"

#include <vector>

Scenes::SceneInfo Scenes::LoadScene(SceneList scene){
    switch (scene){
        case BVHTEST:
            return LoadBVHTestScene();
            break;
        case BUNNYMIRROR:
            return LoadBunnyMirrorScene();
            break;
        case BALLMOVE:
            return LoadBallMoveScene();
            break;
        case BUNNYROTATE:
            return LoadBunnyRotateScene();
            break;
        case CORNELLBOXTEST:
            return LoadCornellBoxTestScene();
            break;
        case MODELCORNELLBOX:
            return LoadModelCornellBoxScene();
            break;
    }
}

void Scenes::advanceSceneFrame(Scenes::SceneList scene, SceneInfo& sceneInfo, float dt){
    switch (scene) {
        case BVHTEST:
            break;
        case BUNNYMIRROR:
            break;
        case BALLMOVE:
            advanceBallScene(sceneInfo, dt);
            break;
    }
}
