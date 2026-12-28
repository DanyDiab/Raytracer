#include "../../headers/Scenes/Instances/InterrogationRoomScene.hpp"

#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Hittable.cuh"
#include "../../headers/Readers/ModelReader.hpp"

#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <cmath>
#include <iostream>
#include <utility>

Scenes::SceneInfo LoadInterrogationRoomScene() {
    constexpr int width = 1200;
    constexpr int height = 600;
    constexpr float scale = 0.01f;
    constexpr float fieldOfView = 55.0f;

    const ViewportInfo viewport{
        .near = 0.001f,
        .far = 20000.0f,
        .width = width,
        .height = height
    };

    CamInfo cameraInfo{};
    cameraInfo.projection = {
        .projType = PERSPECTIVE,
        .fov = fieldOfView
    };
    cameraInfo.quality = {
        .SamplesPerPixel = 10,
        .maxNumBounces = 16
    };

    Scenes::ScenePrimitives primitives =
        FileOps::ModelReader::ReadModel("./models/interogation_room.glb");
    if (primitives.shapeList.empty()) {
        std::cerr << "The interrogation-room model contains no triangle geometry.\n";
    }

    // The model's dimensions are authored in centimeters; its GLTF node
    // transforms already make the room Y-up.
    for (Raytracer::Hittable& hittable : primitives.shapeList) {
        if (hittable.shapeType != Raytracer::SHAPE_TRIANGLE) {
            continue;
        }

        Raytracer::Triangle& triangle = hittable.shape.triangle;
        triangle.p1 *= scale;
        triangle.p2 *= scale;
        triangle.p3 *= scale;
    }

    // No camera is embedded in the GLB. Start inside the room, facing the
    // table and the door at the far end.
    const glm::vec3 cameraPosition(-0.1f, 1.55f, -2.1f);
    const glm::vec3 cameraTarget(-0.1f, 1.0f, 0.0f);
    const glm::vec3 direction = cameraTarget - cameraPosition;
    const float horizontalLength = std::sqrt(
        direction.x * direction.x + direction.z * direction.z
    );
    const float pitch = std::atan2(-direction.y, horizontalLength);
    const float yaw = std::atan2(direction.x, direction.z);

    Camera camera(
        viewport,
        cameraInfo,
        cameraPosition,
        glm::quat(glm::vec3(pitch, yaw, 0.0f))
    );

    return Scenes::SceneInfo{
        .primitives = std::move(primitives),
        .viewport = viewport,
        .camera = camera
    };
}
