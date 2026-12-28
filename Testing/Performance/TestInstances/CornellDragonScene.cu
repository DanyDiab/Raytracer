#include "../PerformanceScene.hpp"

#include "Camera/Camera.hpp"
#include "Hittables/Mesh.hpp"
#include "Readers/ModelReader.hpp"
#include "Scenes/SceneUtil/SceneUtil.hpp"

#include <glm/common.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

#ifndef RAYTRACER_MODEL_DIR
#define RAYTRACER_MODEL_DIR "Models"
#endif

namespace Performance {

namespace {

PerformanceScene makeCornellDragonScene(
    Scenes::ScenePrimitives model,
    const PerformanceConfig& config
) {
    constexpr float boxWidth = 1000.0f;
    constexpr float boxZOffset = 0.0f;
    Scenes::ScenePrimitives primitives;
    SceneUtil::createCornellBox(boxWidth, boxZOffset, primitives);

    const std::size_t sourceMaterialCount = model.materialTable.size();
    const std::size_t materialOffset = primitives.materialTable.size();
    const std::size_t imageOffset = primitives.imageTable.size();
    primitives.imageTable.insert(
        primitives.imageTable.end(), model.imageTable.begin(), model.imageTable.end()
    );

    const std::size_t textureOffset = primitives.textureTable.size();
    for (Raytracer::Texture texture : model.textureTable) {
        if (texture.imageIndex >= 0) {
            texture.imageIndex += static_cast<std::int32_t>(imageOffset);
        }
        primitives.textureTable.push_back(texture);
    }
    for (Raytracer::Material material : model.materialTable) {
        if (material.baseColorTextureIndex >= 0) {
            material.baseColorTextureIndex += static_cast<std::int32_t>(textureOffset);
        }
        primitives.addMaterial(material);
    }
    for (Raytracer::Hittable& hittable : model.shapeList) {
        if (hittable.materialIndex < sourceMaterialCount) {
            hittable.materialIndex = static_cast<std::uint16_t>(
                materialOffset + hittable.materialIndex
            );
        }
    }

    const float infinity = std::numeric_limits<float>::infinity();
    glm::vec3 boundsMin(infinity);
    glm::vec3 boundsMax(-infinity);
    const glm::quat rotation(glm::vec3(0.0f, glm::radians(-70.0f), 0.0f));
    for (const Raytracer::Hittable& hittable : model.shapeList) {
        if (hittable.shapeType != Raytracer::SHAPE_TRIANGLE) {
            continue;
        }
        const Raytracer::Triangle& triangle = hittable.shape.triangle;
        boundsMin = glm::min(boundsMin, rotation * triangle.p1);
        boundsMin = glm::min(boundsMin, rotation * triangle.p2);
        boundsMin = glm::min(boundsMin, rotation * triangle.p3);
        boundsMax = glm::max(boundsMax, rotation * triangle.p1);
        boundsMax = glm::max(boundsMax, rotation * triangle.p2);
        boundsMax = glm::max(boundsMax, rotation * triangle.p3);
    }
    if (model.shapeList.empty() || !std::isfinite(boundsMin.x) || !std::isfinite(boundsMax.x)) {
        throw std::runtime_error("Dragon GLB contains no triangle geometry");
    }

    const glm::vec3 extent = boundsMax - boundsMin;
    const float largestExtent = std::max({extent.x, extent.y, extent.z});
    if (!(largestExtent > 0.0f)) {
        throw std::runtime_error("Dragon GLB has degenerate bounds");
    }

    Raytracer::Transform transform;
    transform.rotation = rotation;
    transform.scale = glm::vec3(boxWidth * 0.7f / largestExtent);
    const glm::vec3 modelCenter = (boundsMin + boundsMax) * 0.5f;
    transform.position = glm::vec3(
        -modelCenter.x * transform.scale.x,
        -boxWidth * 0.5f - boundsMin.y * transform.scale.y,
        -boxWidth * 0.5f - modelCenter.z * transform.scale.z
    );

    Mesh::addMeshToScene(
        Mesh::Mesh{.hittables = std::move(model.shapeList), .transform = transform},
        &primitives
    );

    const ViewportInfo viewport{
        .near = 0.001f,
        .far = 20000.0f,
        .width = config.width,
        .height = config.height
    };
    CamInfo cameraInfo{};
    cameraInfo.projection = {
        .projType = config.projection,
        .fov = 60.0f
    };
    cameraInfo.quality = {
        .SamplesPerPixel = config.samplesPerPixel,
        .maxNumBounces = config.maxBounces
    };
    Camera camera(
        viewport,
        cameraInfo,
        glm::vec3(0.0f, 0.0f, boxZOffset + 800.0f),
        glm::quat(glm::vec3(0.0f, glm::radians(180.0f), 0.0f))
    );

    const std::size_t primitiveCount = primitives.shapeList.size();
    return PerformanceScene{
        .name = "cornell_box_dragon",
        .scene = Scenes::SceneInfo{
            .primitives = std::move(primitives),
            .viewport = viewport,
            .camera = camera
        },
        .primitiveCount = primitiveCount
    };
}

} // namespace

PerformanceScene loadCornellDragonScene(const PerformanceConfig& config) {
    const std::filesystem::path modelPath =
        std::filesystem::path(RAYTRACER_MODEL_DIR) / "dragon.glb";
    if (!std::filesystem::is_regular_file(modelPath)) {
        throw std::runtime_error("Dragon model not found: " + modelPath.string());
    }
    return makeCornellDragonScene(
        FileOps::ModelReader::ReadModel(modelPath.string()),
        config
    );
}

} // namespace Performance
