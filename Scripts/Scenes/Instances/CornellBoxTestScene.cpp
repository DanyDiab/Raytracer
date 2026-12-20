#include "../../headers/Scenes/SceneLoader.hpp"
#include "../../headers/Scenes/SceneUtil/SceneUtil.hpp"
#include "../../headers/Scenes/Instances/CornellBoxTestScene.hpp"
#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Hittable.cuh"

#include <cuda_fp16.h>
#include <glm/ext/vector_float3.hpp>
#include <glm/trigonometric.hpp>
#include <utility>
#include <vector>


Scenes::SceneInfo LoadCornellBoxTestScene(){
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

    Scenes::ScenePrimitives primitives;
    SceneUtil::createCornellBox(boxWidth, boxZOffset, primitives);

    Raytracer::Transform boxTrans;
    float floorY = -boxWidth / 2.0f;
    float halfSize = 150.0f;
    boxTrans.position = glm::vec3(-250, floorY + halfSize, -(boxWidth / 2) + boxZOffset + 150);
    boxTrans.rotation = glm::quat(glm::vec3(0.0f, glm::radians(45.0f), 0.0f));
    boxTrans.scale = glm::vec3(halfSize);

    Raytracer::Material whiteMat{
        .albedo = glm::vec3(1.0f),
        // .emittedColor = glm::vec3(.3f)
    };
    const std::uint16_t whiteMaterial = primitives.addMaterial(whiteMat);

    std::vector<Raytracer::Triangle> boxTris = SceneUtil::createBox(boxTrans, whiteMat);
    for(Raytracer::Triangle tri : boxTris){

        Raytracer::Hittable h = Raytracer::Hittable(tri);
        h.materialIndex = whiteMaterial;

        primitives.shapeList.push_back(h);
    }

    Raytracer::Transform mirrorTrans;
    mirrorTrans.position = glm::vec3(200.0f, floorY + 400.0f, -(boxWidth / 2) - boxZOffset - 50);
    mirrorTrans.rotation = glm::quat(glm::vec3(0.0f, glm::radians(15.0f), 0.0f));
    mirrorTrans.scale = glm::vec3(160.0f, 400.0f, 160.0f);

    Raytracer::Material mirrorMat{
        .albedo = glm::vec3(0.95f, 0.95f, 0.95f),
        .metallic = 1.0f,
        .roughness = 0.05f,
    };
    const std::uint16_t mirrorMaterial = primitives.addMaterial(mirrorMat);

    std::vector<Raytracer::Triangle> mirrorTris = SceneUtil::createBox(mirrorTrans, mirrorMat);
    for(Raytracer::Triangle tri : mirrorTris){

        Raytracer::Hittable h = Raytracer::Hittable(tri);
        h.materialIndex = mirrorMaterial;

        primitives.shapeList.push_back(h);
    }

    Scenes::SceneInfo SI{
        .primitives = std::move(primitives),
        .viewport = vi,
        .camera = cam,
    };

    return SI;
}
