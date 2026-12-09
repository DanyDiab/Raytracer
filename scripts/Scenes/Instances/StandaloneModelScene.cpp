#include "../../headers/Scenes/Instances/StandaloneModelScene.hpp"

#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Hittable.cuh"
#include "../../headers/Readers/ModelReader.hpp"

#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>
#include <iostream>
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

void AppendModel(
    Scenes::ScenePrimitives& scene,
    Scenes::ScenePrimitives model,
    float scale,
    const glm::vec3& translation,
    const glm::quat& rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f)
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

void AddCeilingLight(
    Scenes::ScenePrimitives& scene,
    const glm::vec3& center,
    const glm::vec2& halfSize,
    std::uint16_t materialIndex
) {
    const glm::vec3 a(center.x - halfSize.x, center.y, center.z - halfSize.y);
    const glm::vec3 b(center.x + halfSize.x, center.y, center.z - halfSize.y);
    const glm::vec3 c(center.x + halfSize.x, center.y, center.z + halfSize.y);
    const glm::vec3 d(center.x - halfSize.x, center.y, center.z + halfSize.y);

    Raytracer::Triangle first{};
    first.p1 = a;
    first.p2 = b;
    first.p3 = c;

    Raytracer::Triangle second{};
    second.p1 = a;
    second.p2 = c;
    second.p3 = d;

    Raytracer::Hittable firstLight(first);
    firstLight.materialIndex = materialIndex;
    scene.shapeList.push_back(firstLight);

    Raytracer::Hittable secondLight(second);
    secondLight.materialIndex = materialIndex;
    scene.shapeList.push_back(secondLight);
}

}

Scenes::SceneInfo LoadStandaloneModelScene() {
    constexpr int width = 960;
    constexpr int height = 540;
    constexpr float fieldOfView = 50.0f;
    constexpr float warehouseScale = 0.01f;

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
        .SamplesPerPixel = 100,
        .maxNumBounces = 16
    };

    Scenes::ScenePrimitives warehouse =
        FileOps::ModelReader::ReadModel("./models/garage__warehouse.glb");
    const ModelBounds warehouseBounds = GetModelBounds(warehouse);
    if (!warehouseBounds.hasGeometry) {
        std::cerr << "The warehouse model contains no triangle geometry.\n";
    }

    Scenes::ScenePrimitives primitives;
    AppendModel(primitives, std::move(warehouse), warehouseScale, glm::vec3(0.0f));

    Scenes::ScenePrimitives delorean =
        FileOps::ModelReader::ReadModel("./models/1985_delorean_dmc-12_time_machine_bttf.glb");
    const ModelBounds deloreanBounds = GetModelBounds(delorean);

    // The warehouse GLB is authored in centimeters. Its circular display ring
    // is centered at approximately (-351, -1010) in the warehouse's ground
    // plane; the GLTF node transform in ModelReader has already made it Y-up.
    const glm::vec3 ringCenter(
        -3.51f,
        0.12f, // top of the warehouse floor after converting centimeters to meters
        -10.10f
    );

    glm::vec3 deloreanTranslation = ringCenter;
    const glm::quat deloreanRotation = glm::angleAxis(
        glm::radians(-150.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );
    if (deloreanBounds.hasGeometry) {
        const glm::vec3 deloreanCenter =
            (deloreanBounds.min + deloreanBounds.max) * 0.5f;
        const glm::vec3 desiredCenter = ringCenter + glm::vec3(-0.8f, 0.0f, 0.0f);
        deloreanTranslation = desiredCenter - deloreanRotation * deloreanCenter;
        deloreanTranslation.y = ringCenter.y - deloreanBounds.min.y;
    } else {
        std::cerr << "The DeLorean model contains no triangle geometry.\n";
    }

    AppendModel(
        primitives,
        std::move(delorean),
        1.0f,
        deloreanTranslation,
        deloreanRotation
    );

    // The warehouse asset has no practical indoor lighting, so add soft,
    // warm ceiling panels above the ring for indirect illumination.
    const std::uint16_t ceilingLightMaterial = primitives.addMaterial({
        .albedo = glm::vec3(1.0f),
        .roughness = 1.0f,
        .emittedColor = glm::vec3(3.0f, 2.6f, 2.1f),
    });
    AddCeilingLight(
        primitives,
        glm::vec3(ringCenter.x - 1.25f, 3.75f, ringCenter.z),
        glm::vec2(1.15f, 2.4f),
        ceilingLightMaterial
    );
    AddCeilingLight(
        primitives,
        glm::vec3(ringCenter.x + 1.25f, 3.75f, ringCenter.z),
        glm::vec2(1.15f, 2.4f),
        ceilingLightMaterial
    );

    Raytracer::Hittable mirrorSphere(Raytracer::Sphere{
        .radius = 0.7f,
        .position = glm::vec3(-6.0f, 2.3f, -8.0f)
    });
    mirrorSphere.materialIndex = primitives.addMaterial({
        .albedo = glm::vec3(1.0f),
        .metallic = 0.9f,
        .roughness = 0.06f,
    });
    primitives.shapeList.push_back(mirrorSphere);

    Raytracer::Hittable redLightSphere(Raytracer::Sphere{
        .radius = 0.45f,
        .position = glm::vec3(-0.5f, 2.5f, -9.0f)
    });
    redLightSphere.materialIndex = primitives.addMaterial({
        .albedo = glm::vec3(1.0f, 0.03f, 0.02f),
        .roughness = 1.0f,
        .emittedColor = glm::vec3(4.0f, 0.02f, 0.01f),
    });
    primitives.shapeList.push_back(redLightSphere);

    Raytracer::Hittable backFillLightSphere(Raytracer::Sphere{
        .radius = 1.0f,
        .position = glm::vec3(-7.0f, 2.8f, -1.5f)
    });
    backFillLightSphere.materialIndex = primitives.addMaterial({
        .albedo = glm::vec3(1.0f),
        .roughness = 1.0f,
        .emittedColor = glm::vec3(5.0f, 4.5f, 3.8f),
    });
    primitives.shapeList.push_back(backFillLightSphere);

    const glm::vec3 cameraPosition = ringCenter + glm::vec3(0.0f, 2.4f, 7.0f);
    Camera camera(
        viewport,
        cameraInfo,
        cameraPosition,
        glm::quat(glm::vec3(glm::radians(13.0f), glm::radians(180.0f), 0.0f))
    );

    return Scenes::SceneInfo{
        .primitives = std::move(primitives),
        .viewport = viewport,
        .camera = camera
    };
}
