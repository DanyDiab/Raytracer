#include "../../headers/Scenes/Instances/LiminalJumpScareScene.hpp"

#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Hittable.cuh"
#include "../../headers/Readers/ModelReader.hpp"

#include <glm/common.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <iostream>
#include <iterator>
#include <limits>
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
        for (const glm::vec3& point : {triangle.p1, triangle.p2, triangle.p3}) {
            bounds.min = glm::min(bounds.min, point);
            bounds.max = glm::max(bounds.max, point);
        }
        bounds.hasGeometry = true;
    }

    return bounds;
}

glm::vec3 GetPlacementTranslation(
    const ModelBounds& bounds,
    float scale,
    const glm::vec3& targetCenter,
    const glm::quat& rotation
) {
    const glm::vec3 modelCenter = (bounds.min + bounds.max) * 0.5f;
    glm::vec3 translation = targetCenter - rotation * (modelCenter * scale);
    // Keep the model's lowest point on the room floor.
    translation.y = targetCenter.y - bounds.min.y * scale;
    return translation;
}

void AppendModel(
    Scenes::ScenePrimitives& scene,
    Scenes::ScenePrimitives model,
    float scale,
    const glm::vec3& translation,
    const glm::quat& rotation
) {
    const std::size_t materialOffset = scene.materialTable.size();
    const std::size_t imageOffset = scene.imageTable.size();
    const std::size_t textureOffset = scene.textureTable.size();

    scene.imageTable.insert(
        scene.imageTable.end(),
        std::make_move_iterator(model.imageTable.begin()),
        std::make_move_iterator(model.imageTable.end())
    );

    for (Raytracer::Texture texture : model.textureTable) {
        if (texture.imageIndex >= 0) {
            texture.imageIndex += static_cast<std::int32_t>(imageOffset);
        }
        scene.textureTable.push_back(texture);
    }

    for (Raytracer::Material material : model.materialTable) {
        if (material.baseColorTextureIndex >= 0) {
            material.baseColorTextureIndex += static_cast<std::int32_t>(textureOffset);
        }
        scene.materialTable.push_back(material);
    }

    for (Raytracer::Hittable& hittable : model.shapeList) {
        if (hittable.materialIndex < model.materialTable.size()) {
            hittable.materialIndex = static_cast<std::uint16_t>(
                materialOffset + hittable.materialIndex
            );
        }

        if (hittable.shapeType == Raytracer::SHAPE_TRIANGLE) {
            Raytracer::Triangle& triangle = hittable.shape.triangle;
            triangle.p1 = rotation * (triangle.p1 * scale) + translation;
            triangle.p2 = rotation * (triangle.p2 * scale) + translation;
            triangle.p3 = rotation * (triangle.p3 * scale) + translation;
            triangle.p1Normal = rotation * triangle.p1Normal;
            triangle.p2Normal = rotation * triangle.p2Normal;
            triangle.p3Normal = rotation * triangle.p3Normal;
        }

        scene.shapeList.push_back(std::move(hittable));
    }
}

}

Scenes::SceneInfo LoadLiminalJumpScareScene() {
    constexpr int width = 1200;
    constexpr int height = 600;
    constexpr float fieldOfView = 60.0f;
    constexpr float snowmanScale = 0.45f;
    constexpr float bebopScale = 0.02f;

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
        .SamplesPerPixel = 5,
        .maxNumBounces = 16
    };

    Scenes::ScenePrimitives liminalRoom =
        FileOps::ModelReader::ReadModel("./models/liminal.glb");
    if (!GetModelBounds(liminalRoom).hasGeometry) {
        std::cerr << "The liminal room model contains no triangle geometry.\n";
    }

    Scenes::ScenePrimitives primitives;
    AppendModel(
        primitives,
        std::move(liminalRoom),
        1.0f,
        glm::vec3(0.0f),
        glm::quat(1.0f, 0.0f, 0.0f, 0.0f)
    );

    // The exported room camera is at (0, 1.5, 0), facing toward +X and the
    // elevator wall. Keep the two characters near that far end for this test.
    constexpr float characterX = 11.0f;
    constexpr float snowmanZ = 1.0f;
    constexpr float bebopZ = -1.0f; // Camera-right is toward negative Z.
    const glm::quat characterRotation(1.0f, 0.0f, 0.0f, 0.0f);

    Scenes::ScenePrimitives snowman =
        FileOps::ModelReader::ReadModel("./models/snowman.glb");
    const ModelBounds snowmanBounds = GetModelBounds(snowman);
    if (snowmanBounds.hasGeometry) {
        const glm::vec3 targetCenter(characterX, 0.0f, snowmanZ);
        AppendModel(
            primitives,
            std::move(snowman),
            snowmanScale,
            GetPlacementTranslation(
                snowmanBounds,
                snowmanScale,
                targetCenter,
                characterRotation
            ),
            characterRotation
        );
    } else {
        std::cerr << "The snowman model contains no triangle geometry.\n";
    }

    Scenes::ScenePrimitives bebop =
        FileOps::ModelReader::ReadModel("./models/bebop3.glb");
    const ModelBounds bebopBounds = GetModelBounds(bebop);
    if (bebopBounds.hasGeometry) {
        const glm::vec3 targetCenter(characterX, 0.0f, bebopZ);
        AppendModel(
            primitives,
            std::move(bebop),
            bebopScale,
            GetPlacementTranslation(
                bebopBounds,
                bebopScale,
                targetCenter,
                characterRotation
            ),
            characterRotation
        );
    } else {
        std::cerr << "The Bebop model contains no triangle geometry.\n";
    }

    Camera camera(
        viewport,
        cameraInfo,
        glm::vec3(0.0f, 1.5f, 0.0f),
        glm::quat(glm::vec3(0.0f, glm::radians(90.0f), 0.0f))
    );

    return Scenes::SceneInfo{
        .primitives = std::move(primitives),
        .viewport = viewport,
        .camera = camera
    };
}
