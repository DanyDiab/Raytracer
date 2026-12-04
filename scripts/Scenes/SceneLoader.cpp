#include "../headers/Scenes/SceneLoader.hpp"
#include "../headers/Scenes/BVHTestScene.hpp"
#include "../headers/Scenes/BunnyMirrorScene.hpp"
#include "../headers/Scenes/BallMoveScene.hpp"
#include "../headers/Scenes/BunnyRotateScene.hpp"
#include "../headers/Scenes/CornellBoxTestScene.hpp"
#include "../headers/Scenes/ModelCornellBoxScene.hpp"

#include "../headers/Hittables/Hittable.cuh"

#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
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
        case MODELCORNELLBOX: {
            // 60 frames at 30 FPS is 2 seconds per revolution:
            // 360 degrees / 2 seconds = 180 degrees per second,
            // which advances 6 degrees each 1/30-second frame.
            constexpr float rotationDegreesPerSecond = 180.0f;
            const glm::quat rotationDelta = glm::angleAxis(
                glm::radians(rotationDegreesPerSecond * dt),
                glm::vec3(0.0f, 1.0f, 0.0f)
            );
            const glm::vec3 pivot = sceneInfo.animatedMeshPivot;
            const std::size_t meshEnd = sceneInfo.animatedMeshStartIndex + sceneInfo.animatedMeshCount;

            for (std::size_t i = sceneInfo.animatedMeshStartIndex; i < meshEnd; ++i) {
                Raytracer::Triangle& triangle = sceneInfo.shapeList[i].shape.triangle;
                triangle.p1 = pivot + rotationDelta * (triangle.p1 - pivot);
                triangle.p2 = pivot + rotationDelta * (triangle.p2 - pivot);
                triangle.p3 = pivot + rotationDelta * (triangle.p3 - pivot);
                triangle.p1Normal = rotationDelta * triangle.p1Normal;
                triangle.p2Normal = rotationDelta * triangle.p2Normal;
                triangle.p3Normal = rotationDelta * triangle.p3Normal;
            }
            break;
        }
    }
}
