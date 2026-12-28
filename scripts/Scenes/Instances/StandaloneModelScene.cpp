#include "../../headers/Scenes/Instances/StandaloneModelScene.hpp"

#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Hittable.cuh"
#include "../../headers/Readers/ModelReader.hpp"

#include <glm/common.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>

namespace {

struct ModelBounds {
    glm::vec3 min;
    glm::vec3 max;
    bool hasGeometry = false;
};

ModelBounds GetModelBounds(const Scenes::ScenePrimitives& model) {
    const float infinity = std::numeric_limits<float>::infinity();
    ModelBounds bounds{glm::vec3(infinity), glm::vec3(-infinity), false};

    for (const Raytracer::Hittable& hittable : model.shapeList) {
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

} // namespace

Scenes::SceneInfo LoadStandaloneModelScene() {
    constexpr int width = 960;
    constexpr int height = 540;
    constexpr int samplesPerPixel = 10;
    constexpr int maxBounces = 16;
    constexpr float fieldOfView = 65.0f;

    Scenes::ScenePrimitives primitives =
        FileOps::ModelReader::ReadModel("./Models/sponza.glb");
    const ModelBounds bounds = GetModelBounds(primitives);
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
    const float lateralExtent = std::min(extent.x, extent.z);
    if (!(lateralExtent > 0.0f)) {
        throw std::runtime_error("Sponza GLB has degenerate horizontal bounds");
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
        .width = width,
        .height = height
    };
    CamInfo cameraInfo{};
    cameraInfo.projection = {
        .projType = PERSPECTIVE,
        .fov = fieldOfView
    };
    cameraInfo.quality = {
        .SamplesPerPixel = samplesPerPixel,
        .maxNumBounces = maxBounces
    };

    Camera camera(
        viewport,
        cameraInfo,
        cameraPosition,
        glm::quat(glm::vec3(pitch, yaw, 0.0f))
    );

    const glm::vec3 forwardAxis = lookAlongX
        ? glm::vec3(1.0f, 0.0f, 0.0f)
        : glm::vec3(0.0f, 0.0f, 1.0f);
    const glm::vec3 sideAxis = lookAlongX
        ? glm::vec3(0.0f, 0.0f, 1.0f)
        : glm::vec3(1.0f, 0.0f, 0.0f);
    const float lightRadius = lateralExtent * 0.025f;
    glm::vec3 lightCenter = center + forwardAxis * (axisExtent * 0.04f);
    lightCenter.y = bounds.min.y + extent.y * 0.12f + lightRadius;
    const float lightStackSpacing = lightRadius * 2.5f;

    const auto addEmissiveSphere = [&primitives, lightRadius](
        const glm::vec3& position,
        const glm::vec3& emittedColor
    ) {
        const std::uint16_t materialIndex = primitives.addMaterial({
            .albedo = glm::vec3(1.0f),
            .emittedColor = emittedColor
        });
        Raytracer::Hittable sphereHit(Raytracer::Sphere{
            .radius = lightRadius,
            .position = position
        });
        sphereHit.materialIndex = materialIndex;
        primitives.shapeList.push_back(sphereHit);
    };

    addEmissiveSphere(
        lightCenter,
        glm::vec3(8.0f, 0.15f, 0.15f)
    );
    addEmissiveSphere(
        lightCenter + glm::vec3(0.0f, lightStackSpacing, 0.0f),
        glm::vec3(8.0f)
    );
    addEmissiveSphere(
        lightCenter + glm::vec3(0.0f, lightStackSpacing * 2.0f, 0.0f),
        glm::vec3(0.15f, 8.0f, 0.15f)
    );

    const float glassRadius = lightRadius * 1.35f;
    glm::vec3 glassPosition = center
        + forwardAxis * (axisExtent * 0.10f)
        + sideAxis * (lightRadius * 5.0f);
    glassPosition.y = bounds.min.y + glassRadius;
    const std::uint16_t glassMaterial = primitives.addMaterial({
        .albedo = glm::vec3(0.98f),
        .roughness = 0.0f,
        .transmission = 0.0f
    });
    Raytracer::Hittable glassSphere(Raytracer::Sphere{
        .radius = glassRadius,
        .position = glassPosition
    });
    glassSphere.materialIndex = glassMaterial;
    primitives.shapeList.push_back(glassSphere);

    return Scenes::SceneInfo{
        .primitives = std::move(primitives),
        .viewport = viewport,
        .camera = camera,
        .exposure = 1.0f
    };
}
