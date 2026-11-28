#include "../headers/Scenes/SceneLoader.hpp"
#include "../headers/Scenes/CornellBox.hpp"
#include "../headers/Camera/Camera.hpp"
#include "../headers/Hittables/Hittable.cuh"

#include <vector>


Scenes::SceneInfo LoadBunnyRotateScene(){
    ViewportInfo vi{
        .near = .001f,
        .far = 20000.0f,
        .width = 960,
        .height = 540
    };

    CamInfo camInfo;

    camInfo.projection = {
        .projType = PERSPECTIVE,
        .fov = 60
    };

    camInfo.quality = {
        .SamplesPerPixel = 10,
        .maxNumBounces = 50
    };

    float boxWidth = 1000.0f;
    float boxZOffset = 0.0f;

    Camera cam(
        vi,
        camInfo,
        glm::vec3(0.0f, 0.0f, boxZOffset + 800.0f),
        glm::quat(glm::vec3(0.0f, glm::radians(180.0f), 0.0f))
    );

    std::vector<Raytracer::Hittable> shapeList = createCornellBox(boxWidth, boxZOffset);

    Scenes::SceneInfo SI{
        .shapeList = shapeList,
        .viewport = vi,
        .camera = cam,
    };

    return SI;
}
