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
    constexpr int samplesPerPixel = 100;
    constexpr int maxBounces = 16;
    constexpr float fieldOfView = 45.0f;

    Scenes::ScenePrimitives primitives =
        FileOps::ModelReader::ReadModel("./Models/office_props_pack.glb");
    ModelBounds bounds = GetModelBounds(primitives);
    if (!bounds.hasGeometry) {
        throw std::runtime_error("Model contains no triangle geometry");
    }

    const glm::vec3 originalCenter = (bounds.min + bounds.max) * 0.5f;
    const glm::quat modelRotation = glm::quat(glm::vec3(0.0f, -90.0f, 0.0f));
    for (Raytracer::Hittable& hittable : primitives.shapeList) {
        if (hittable.shapeType != Raytracer::SHAPE_TRIANGLE) {
            continue;
        }

        Raytracer::Triangle& triangle = hittable.shape.triangle;
        triangle.p1 = originalCenter + modelRotation * (triangle.p1 - originalCenter);
        triangle.p2 = originalCenter + modelRotation * (triangle.p2 - originalCenter);
        triangle.p3 = originalCenter + modelRotation * (triangle.p3 - originalCenter);
        triangle.p1Normal = modelRotation * triangle.p1Normal;
        triangle.p2Normal = modelRotation * triangle.p2Normal;
        triangle.p3Normal = modelRotation * triangle.p3Normal;
    }

    bounds = GetModelBounds(primitives);
    const glm::vec3 extent = bounds.max - bounds.min;
    const glm::vec3 center = (bounds.min + bounds.max) * 0.5f;
    const bool lookAlongX = extent.x > extent.z;
    const float axisExtent = lookAlongX ? extent.x : extent.z;
    if (!(axisExtent > 0.0f) || !(extent.y > 0.0f)) {
        throw std::runtime_error("Model has degenerate bounds");
    }
    const float lateralExtent = std::min(extent.x, extent.z);
    if (!(lateralExtent > 0.0f)) {
        throw std::runtime_error("Model has degenerate horizontal bounds");
    }

    const glm::vec3 forwardAxis = lookAlongX
        ? glm::vec3(1.0f, 0.0f, 0.0f)
        : glm::vec3(0.0f, 0.0f, 1.0f);
    const glm::vec3 sideAxis = lookAlongX
        ? glm::vec3(0.0f, 0.0f, 1.0f)
        : glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 lookTarget = center;
    glm::vec3 cameraPosition = center
        + forwardAxis * (axisExtent * 0.35f)
        + sideAxis * (lateralExtent * 1.0f);
    cameraPosition.y = bounds.max.y + extent.y * 0.65f;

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

    const float lightRadius = lateralExtent * 0.25f;
    glm::vec3 lightCenter = center + forwardAxis * (axisExtent * 0.04f);
    lightCenter.y = bounds.max.y + lateralExtent * 0.75f;

    float sunStrength = 20.0f;
    const std::uint16_t lightMaterial = primitives.addMaterial({
        .albedo = glm::vec3(1.0f),
        .emittedColor = glm::vec3(8.0f * sunStrength, 7.2f * sunStrength, 5.2f * sunStrength)
    });
    Raytracer::Hittable sunSphere(Raytracer::Sphere{
        .radius = lightRadius,
        .position = lightCenter
    });
    sunSphere.materialIndex = lightMaterial;
    primitives.shapeList.push_back(sunSphere);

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
