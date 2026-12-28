#include "../../headers/Scenes/SceneLoader.hpp"
#include "../../headers/Scenes/SceneUtil/SceneUtil.hpp"
#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Hittable.cuh"
#include "../../headers/Hittables/Mesh.hpp"
#include "../../headers/Readers/ModelReader.hpp"

#include <algorithm>
#include <utility>
#include <vector>


Scenes::SceneInfo LoadBunnyRotateScene(){
    ViewportInfo vi{
        .near = .001f,
        .far = 20000.0f,
        .width = 540,
        .height = 540
    };

    CamInfo camInfo;

    camInfo.projection = {
        .projType = PERSPECTIVE,
        .fov = 60
    };

    camInfo.quality = {
        .SamplesPerPixel = 20,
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

    Scenes::ScenePrimitives primitives;
    SceneUtil::createCornellBox(boxWidth, boxZOffset, primitives);

    Scenes::ScenePrimitives sp = FileOps::ModelReader::ReadModel("./models/stanford-bunny.obj");
    if (sp.shapeList.empty()) {
        return Scenes::SceneInfo{
            .primitives = std::move(primitives),
            .viewport = vi,
            .camera = cam,
        };
    }

    const std::uint16_t bunnyMaterialIndex = primitives.addMaterial({
        .albedo = glm::vec3(0.9f, 0.85f, 0.75f),
    });
    for (Raytracer::Hittable& hittable : sp.shapeList) {
        hittable.materialIndex = bunnyMaterialIndex;
    }

    Mesh::Mesh mesh;
    mesh.hittables = sp.shapeList;

    Raytracer::Transform meshTrans;

    meshTrans.rotation = glm::vec3(0.0f);
    meshTrans.scale = glm::vec3(3000.0f);

    float lowestY = sp.shapeList.front().shape.triangle.p1.y;
    for (const Raytracer::Hittable& hittable : sp.shapeList) {
        if (hittable.shapeType != Raytracer::SHAPE_TRIANGLE) {
            continue;
        }
        const Raytracer::Triangle& triangle = hittable.shape.triangle;
        lowestY = std::min({lowestY, triangle.p1.y, triangle.p2.y, triangle.p3.y});
    }

    float floorY = -boxWidth / 2.0f;
    meshTrans.position = glm::vec3(0.0f, floorY - lowestY * meshTrans.scale.y, -boxWidth / 2.0f);

    mesh.transform = meshTrans;

    Mesh::addMeshToScene(mesh, &primitives);

    Scenes::SceneInfo SI{
        .primitives = std::move(primitives),
        .viewport = vi,
        .camera = cam,
    };

    return SI;
}
