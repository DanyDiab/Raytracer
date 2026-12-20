<<<<<<<< HEAD:Scripts/Scenes/BunnyMirrorScene.cpp
#include "../Headers/Scenes/SceneLoader.hpp"
#include "../Headers/Camera/Camera.hpp"
#include "../Headers/Hittables/Mesh.hpp"
#include "../Headers/Util/ObjReader.hpp"
========
#include "../../headers/Scenes/SceneLoader.hpp"
#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Mesh.hpp"
#include "../../headers/Readers/ModelReader.hpp"
>>>>>>>> main:Scripts/Scenes/Instances/BunnyMirrorScene.cpp

#include <utility>



Scenes::SceneInfo LoadBunnyMirrorScene(){
    ViewportInfo vi{
        .near = .001f,
        .far = 20000.0f,
        .width = 960,
        .height = 540
    };


    CamInfo camInfo;

    camInfo.projection = {
        .projType = PERSPECTIVE,
        .fov = 60
    };

    camInfo.quality = {
        .SamplesPerPixel = 100,
        .maxNumBounces = 25
    };

    Camera cam(
        vi,
        camInfo,
        glm::vec3(0.0f, 60.0f, 160.0f),
        glm::quat(glm::vec3(glm::radians(-8.0f), glm::radians(90.0f), 0.0f))
    );


    Raytracer::Sphere ground = Raytracer::Sphere{
        .radius = 10000.0f,
        .position = glm::vec3(0.0f, -10010.0f, 0.0f),
    };

    // 16, 33, 17
    Raytracer::Hittable groundHit = Raytracer::Hittable(ground);
    Scenes::ScenePrimitives primitives;
    const std::uint16_t groundMaterial = primitives.addMaterial({
        .albedo = glm::vec3(16.0f/255.0f, 33.0f/255.0f, 17.0f/255.0f),
    });
    groundHit.materialIndex = groundMaterial;


    Raytracer::Sphere sphere = Raytracer::Sphere{
        .radius = 50.0f,
        .position = glm::vec3(-110.0f, 100.0f, 0.0f),
    };

// 27, 22, 33
    Raytracer::Hittable sphereHit = Raytracer::Hittable(sphere);
    const std::uint16_t sphereMaterial = primitives.addMaterial({
        .albedo = glm::vec3(27.0f / 255.0f, 22.0 / 255.0f, 33 / 255.0f),
        .metallic = 0.0f,
        .roughness = 0.8f
    });
    sphereHit.materialIndex = sphereMaterial;

    Raytracer::Triangle mirror1 = Raytracer::Triangle{
        .p1 = glm::vec3(-100.0f, 20.0f, 300.0f),
        .p2 = glm::vec3(-90.0f, 20.0f, -300.0f),
        .p3 = glm::vec3(-95.0f, 400.0f, 0.0f),
    };

// 27, 22, 33
    Raytracer::Hittable mirror1Hit = Raytracer::Hittable(mirror1);

    const std::uint16_t mirrorMaterial = primitives.addMaterial({
        .albedo = glm::vec3(.8f,.8f,.8f),
        .metallic = 1.0f
    });
    mirror1Hit.materialIndex = mirrorMaterial;


    Raytracer::Triangle mirror2 = Raytracer::Triangle{
        .p1 = glm::vec3(150.0f, 20.0f, 300.0f),
        .p2 = glm::vec3(140.0f, 20.0f, -300.0f),
        .p3 = glm::vec3(145.0f, 400.0f, 0.0f),
    };

// 27, 22, 33
    Raytracer::Hittable mirror2Hit = Raytracer::Hittable(mirror2);
    mirror2Hit.materialIndex = mirrorMaterial;

    Raytracer::Sphere sun = Raytracer::Sphere{
        .radius = 5000.0f,
        .position = glm::vec3(0.0f, 10000.0f, 0.0f),
    };

    Raytracer::Hittable sunHit = Raytracer::Hittable(sun);
    const std::uint16_t sunMaterial = primitives.addMaterial({
        .albedo = glm::vec3(1.0f),
        .emittedColor = glm::vec3(1.0f)
    });
    sunHit.materialIndex = sunMaterial;

    std::vector<Raytracer::Hittable>& shapeList = primitives.shapeList;

    shapeList.push_back(groundHit);
    shapeList.push_back(sunHit);
    shapeList.push_back(mirror1Hit);
    shapeList.push_back(mirror2Hit);


    Scenes::ScenePrimitives sp = FileOps::ModelReader::ReadModel("./models/stanford-bunny.obj");
    const std::uint16_t bunnyMaterialIndex = primitives.addMaterial({
        .albedo = glm::vec3(1.0f, 0.0f, 0.0f),
        .metallic = 1.0f,
    });
    for (Raytracer::Hittable& hittable : sp.shapeList) {
        hittable.materialIndex = bunnyMaterialIndex;
    }

    Mesh::Mesh mesh;
    mesh.hittables = sp.shapeList;

    Raytracer::Transform meshTrans;

    meshTrans.position = glm::vec3(-20, 0, 0);
    meshTrans.rotation = glm::vec3(glm::vec3(0, glm::radians(150.0f), 0));
    meshTrans.scale = glm::vec3(1000.0f);

    mesh.transform = meshTrans;

    Mesh::addMeshToScene(mesh, &primitives);


    Scenes::SceneInfo SI{
        .primitives = std::move(primitives),
        .viewport = vi,
        .camera = cam,
    };

    return SI;

}
