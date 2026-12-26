#include "SponzaRenderTest.hpp"

#include "Camera/Camera.hpp"
#include "Readers/ModelReader.hpp"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#ifndef RAYTRACER_MODEL_DIR
#define RAYTRACER_MODEL_DIR "Models"
#endif

namespace Performance::TestInstances {

namespace {

constexpr float kFieldOfView = 65.0f;

struct ModelBounds {
    glm::vec3 min;
    glm::vec3 max;
    bool hasGeometry = false;
};

ModelBounds getTriangleBounds(const Scenes::ScenePrimitives& primitives) {
    const float infinity = std::numeric_limits<float>::infinity();
    ModelBounds bounds{glm::vec3(infinity), glm::vec3(-infinity), false};

    for (const Raytracer::Hittable& hittable : primitives.shapeList) {
        if (hittable.shapeType != Raytracer::SHAPE_TRIANGLE) {
            continue;
        }

        const Raytracer::Triangle& triangle = hittable.shape.triangle;
        bounds.min = glm::min(bounds.min, triangle.p1);
        bounds.min = glm::min(bounds.min, triangle.p2);
        bounds.min = glm::min(bounds.min, triangle.p3);
        bounds.max = glm::max(bounds.max, triangle.p1);
        bounds.max = glm::max(bounds.max, triangle.p2);
        bounds.max = glm::max(bounds.max, triangle.p3);
        bounds.hasGeometry = true;
    }
    return bounds;
}

PerformanceScene makeSponzaScene(
    Scenes::ScenePrimitives primitives,
    const PerformanceConfig& config
) {
    const ModelBounds bounds = getTriangleBounds(primitives);
    if (!bounds.hasGeometry) {
        throw std::runtime_error("Sponza GLB contains no triangle geometry");
    }

    const glm::vec3 extent = bounds.max - bounds.min;
    const glm::vec3 center = (bounds.min + bounds.max) * 0.5f;
    const bool lookAlongX = extent.x > extent.z;
    const float axisExtent = lookAlongX ? extent.x : extent.z;
    if (!(axisExtent > 0.0f) || !(extent.y > 0.0f)) {
        throw std::runtime_error("Sponza GLB has degenerate bounds");
    }

    glm::vec3 cameraPosition = center;
    glm::vec3 lookTarget = center;
    if (lookAlongX) {
        cameraPosition.x -= axisExtent * 0.18f;
        lookTarget.x += axisExtent * 0.18f;
    } else {
        cameraPosition.z -= axisExtent * 0.18f;
        lookTarget.z += axisExtent * 0.18f;
    }
    cameraPosition.y = bounds.min.y + extent.y * 0.12f;
    lookTarget.y = bounds.min.y + extent.y * 0.32f;

    const glm::vec3 direction = lookTarget - cameraPosition;
    const float horizontalLength = std::sqrt(
        direction.x * direction.x + direction.z * direction.z
    );
    const float pitch = std::atan2(-direction.y, horizontalLength);
    const float yaw = std::atan2(direction.x, direction.z);

    const ViewportInfo viewport{
        .near = 0.001f,
        .far = 20000.0f,
        .width = config.width,
        .height = config.height
    };
    CamInfo cameraInfo{};
    cameraInfo.projection = {
        .projType = config.projection,
        .fov = kFieldOfView
    };
    cameraInfo.quality = {
        .SamplesPerPixel = config.samplesPerPixel,
        .maxNumBounces = config.maxBounces
    };

    Camera camera(
        viewport,
        cameraInfo,
        cameraPosition,
        glm::quat(glm::vec3(pitch, yaw, 0.0f))
    );
    const std::size_t primitiveCount = primitives.shapeList.size();
    return PerformanceScene{
        .name = "sponza",
        .scene = Scenes::SceneInfo{
            .primitives = std::move(primitives),
            .viewport = viewport,
            .camera = camera
        },
        .primitiveCount = primitiveCount
    };
}

} // namespace

PerformanceScene loadSponzaScene(const PerformanceConfig& config) {
    const std::filesystem::path modelPath =
        std::filesystem::path(RAYTRACER_MODEL_DIR) / "sponza.glb";
    if (!std::filesystem::is_regular_file(modelPath)) {
        throw std::runtime_error("Sponza model not found: " + modelPath.string());
    }

    Scenes::ScenePrimitives primitives = FileOps::ModelReader::ReadModel(modelPath.string());
    return makeSponzaScene(std::move(primitives), config);
}

} // namespace Performance::TestInstances
