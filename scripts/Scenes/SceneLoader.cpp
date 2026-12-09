#include "../headers/Scenes/SceneLoader.hpp"
#include "../headers/Scenes/Instances/BVHTestScene.hpp"
#include "../headers/Scenes/Instances/BunnyMirrorScene.hpp"
#include "../headers/Scenes/Instances/BallMoveScene.hpp"
#include "../headers/Scenes/Instances/BunnyRotateScene.hpp"
#include "../headers/Scenes/Instances/CornellBoxTestScene.hpp"
#include "../headers/Scenes/Instances/ModelCornellBoxScene.hpp"
#include "../headers/Scenes/Instances/StandaloneModelScene.hpp"

#include "../headers/Hittables/Hittable.cuh"

#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <stdexcept>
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
        case STANDALONEMODEL:
            return LoadStandaloneModelScene();
            break;
        default:
            throw std::invalid_argument("Unknown scene type");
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
            constexpr float rotationDegreesPerSecond = 180.0f;
            const glm::quat rotationDelta = glm::angleAxis(
                glm::radians(rotationDegreesPerSecond * dt),
                glm::vec3(0.0f, 1.0f, 0.0f)
            );
            const glm::vec3 pivot = sceneInfo.animatedMeshPivot;
            const std::size_t meshEnd = sceneInfo.animatedMeshStartIndex + sceneInfo.animatedMeshCount;

            for (std::size_t i = sceneInfo.animatedMeshStartIndex; i < meshEnd; ++i) {
                Raytracer::Triangle& triangle = sceneInfo.primitives.shapeList[i].shape.triangle;
                triangle.p1 = pivot + rotationDelta * (triangle.p1 - pivot);
                triangle.p2 = pivot + rotationDelta * (triangle.p2 - pivot);
                triangle.p3 = pivot + rotationDelta * (triangle.p3 - pivot);
                triangle.p1Normal = rotationDelta * triangle.p1Normal;
                triangle.p2Normal = rotationDelta * triangle.p2Normal;
                triangle.p3Normal = rotationDelta * triangle.p3Normal;
            }
            break;
        }
        case STANDALONEMODEL:
            break;
    }
}
