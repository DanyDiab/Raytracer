#include "../../headers/Scenes/Instances/StandaloneModelScene.hpp"

#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Hittable.cuh"
#include "../../headers/Readers/ModelReader.hpp"

#include <algorithm>
#include <cmath>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <iostream>
#include <limits>
#include <utility>

Scenes::SceneInfo LoadStandaloneModelScene() {
    constexpr int width = 540;
    constexpr int height = 720;
    constexpr float fieldOfView = 50.0f;
    constexpr float targetLargestExtent = 8.0f;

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
        .SamplesPerPixel = 24,
        .maxNumBounces = 30
    };

    Scenes::ScenePrimitives primitives =
        FileOps::ModelReader::ReadModel("./models/cathedral_of_barcelona_-_side_entrance.glb");

    const float infinity = std::numeric_limits<float>::infinity();
    glm::vec3 boundsMin(infinity);
    glm::vec3 boundsMax(-infinity);
    bool hasGeometry = false;

    for (const Raytracer::Hittable& hittable : primitives.shapeList) {
        if (hittable.shapeType != Raytracer::SHAPE_TRIANGLE) {
            continue;
        }

        const Raytracer::Triangle& triangle = hittable.shape.triangle;
        boundsMin = glm::min(boundsMin, triangle.p1);
        boundsMin = glm::min(boundsMin, triangle.p2);
        boundsMin = glm::min(boundsMin, triangle.p3);
        boundsMax = glm::max(boundsMax, triangle.p1);
        boundsMax = glm::max(boundsMax, triangle.p2);
        boundsMax = glm::max(boundsMax, triangle.p3);
        hasGeometry = true;
    }

    glm::vec3 modelCenterInScene(0.0f, targetLargestExtent * 0.5f, 0.0f);
    glm::vec3 cameraTarget(0.0f, targetLargestExtent * 0.49f, 0.0f);
    float modelRadius = targetLargestExtent * 0.5f;

    if (hasGeometry) {
        const glm::vec3 modelCenter = (boundsMin + boundsMax) * 0.5f;
        const glm::vec3 modelExtent = boundsMax - boundsMin;
        const float largestExtent =
            std::max({modelExtent.x, modelExtent.y, modelExtent.z});

        if (largestExtent > 0.0f) {
            const float scale = targetLargestExtent / largestExtent;
            const glm::vec3 scaledExtent = modelExtent * scale;
            modelCenterInScene.y = scaledExtent.y * 0.5f;
            // Aim at the carved tympanum immediately above the doorway.
            cameraTarget.y = scaledExtent.y * 0.49f;
            modelRadius = glm::length(scaledExtent) * 0.5f;

            for (Raytracer::Hittable& hittable : primitives.shapeList) {
                if (hittable.shapeType != Raytracer::SHAPE_TRIANGLE) {
                    continue;
                }

                Raytracer::Triangle& triangle = hittable.shape.triangle;
                triangle.p1 = (triangle.p1 - modelCenter) * scale + modelCenterInScene;
                triangle.p2 = (triangle.p2 - modelCenter) * scale + modelCenterInScene;
                triangle.p3 = (triangle.p3 - modelCenter) * scale + modelCenterInScene;
            }
        }
    } else {
        std::cerr << "The standalone cathedral model contains no triangle geometry.\n";
    }

    const float verticalHalfFov = glm::radians(fieldOfView) * 0.5f;
    const float aspectRatio = static_cast<float>(width) / height;
    const float horizontalHalfFov =
        std::atan(std::tan(verticalHalfFov) * aspectRatio);
    const float cameraDistance = std::max(
        modelRadius / std::sin(verticalHalfFov),
        modelRadius / std::sin(horizontalHalfFov)
    ) * 0.30f;

    Camera camera(
        viewport,
        cameraInfo,
        glm::vec3(cameraTarget.x, cameraTarget.y, cameraTarget.z + cameraDistance),
        glm::quat(glm::vec3(0.0f, glm::radians(180.0f), 0.0f))
    );

    return Scenes::SceneInfo{
        .primitives = std::move(primitives),
        .viewport = viewport,
        .camera = camera
    };
}
