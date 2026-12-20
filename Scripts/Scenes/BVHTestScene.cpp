<<<<<<<< HEAD:Scripts/Scenes/BVHTestScene.cpp
#include "../Headers/Scenes/SceneLoader.hpp"
#include "../Headers/Camera/Camera.hpp"
#include "../Headers/Hittables/Mesh.hpp"
#include "../Headers/Util/ObjReader.hpp"
========
#include "../../headers/Scenes/SceneLoader.hpp"
#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Mesh.hpp"
#include "CamInfo.hpp"
#include <utility>
>>>>>>>> main:Scripts/Scenes/Instances/BVHTestScene.cpp
#include <vector>


// chat created
Scenes::SceneInfo LoadBVHTestScene(){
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

    Scenes::ScenePrimitives primitives;

<<<<<<<< HEAD:Scripts/Scenes/BVHTestScene.cpp
    std::vector<Raytracer::Hittable> shapeList;

========
>>>>>>>> main:Scripts/Scenes/Instances/BVHTestScene.cpp

    Raytracer::Sphere sphere = Raytracer::Sphere{
        .radius = 50.0f,
        .position = glm::vec3(-20, 0, 0),
    };
// 27, 22, 33
    Raytracer::Hittable sphereHit = Raytracer::Hittable(sphere);
<<<<<<<< HEAD:Scripts/Scenes/BVHTestScene.cpp
    sphereHit.mat = {
========
    const std::uint16_t sphereMaterial = primitives.addMaterial({
>>>>>>>> main:Scripts/Scenes/Instances/BVHTestScene.cpp
        .albedo = glm::vec3(27.0f / 255.0f, 22.0 / 255.0f, 33 / 255.0f),
        .metallic = 0.0f,
    });
    sphereHit.materialIndex = sphereMaterial;

    primitives.shapeList.push_back(sphereHit);

    Raytracer::Triangle mirror1 = Raytracer::Triangle{
        .p1 = glm::vec3(-100.0f, 20.0f, 300.0f),
        .p2 = glm::vec3(-90.0f, 20.0f, -300.0f),
        .p3 = glm::vec3(-95.0f, 400.0f, 0.0f),
    };

// 27, 22, 33
    Raytracer::Hittable mirror1Hit = Raytracer::Hittable(mirror1);
<<<<<<<< HEAD:Scripts/Scenes/BVHTestScene.cpp
    mirror1Hit.mat = {
========
    const std::uint16_t mirrorMaterial = primitives.addMaterial({
>>>>>>>> main:Scripts/Scenes/Instances/BVHTestScene.cpp
        .albedo = glm::vec3(.8f,.8f,.8f),
        .metallic = 1.0f
    });
    mirror1Hit.materialIndex = mirrorMaterial;

<<<<<<<< HEAD:Scripts/Scenes/BVHTestScene.cpp
    shapeList.push_back(mirror1Hit);


========
    primitives.shapeList.push_back(mirror1Hit);
>>>>>>>> main:Scripts/Scenes/Instances/BVHTestScene.cpp

    Raytracer::Triangle mirror2 = Raytracer::Triangle{
        .p1 = glm::vec3(150.0f, 20.0f, 300.0f),
        .p2 = glm::vec3(140.0f, 20.0f, -300.0f),
        .p3 = glm::vec3(145.0f, 400.0f, 0.0f),
    };
    // 27, 22, 33
    Raytracer::Hittable mirror2Hit = Raytracer::Hittable(mirror2);
<<<<<<<< HEAD:Scripts/Scenes/BVHTestScene.cpp
    mirror2Hit.mat = {
        .albedo = glm::vec3(.8f,.8f,.8f),
        .metallic = 1.0f
    };
    shapeList.push_back(mirror2Hit);
========
    mirror2Hit.materialIndex = mirrorMaterial;
    primitives.shapeList.push_back(mirror2Hit);
>>>>>>>> main:Scripts/Scenes/Instances/BVHTestScene.cpp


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

    primitives.shapeList.push_back(sunHit);



    Scenes::SceneInfo SI{
        .primitives = std::move(primitives),
        .viewport = vi,
        .camera = cam
    };

    return SI;

}
