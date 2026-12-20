#include "../../headers/Scenes/SceneLoader.hpp"
#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Mesh.hpp"

#include "Hittable.cuh"
#include "Sphere.cuh"
#include <utility>
#include <vector>


// chat created
Scenes::SceneInfo LoadBallMoveScene(){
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
        glm::vec3(0.0f, 0.0f, -140.0f),
        glm::quat(glm::vec3(glm::radians(0.0f), glm::radians(0.0f), 0.0f))
    );

    Scenes::ScenePrimitives primitives;

    Raytracer::Sphere Metalsphere = Raytracer::Sphere{
        .radius = 50.0f,
        .position = glm::vec3(0.0f, 0.0f, 70.0f),
    };

    Raytracer::Hittable MetalsphereHit = Raytracer::Hittable(Metalsphere);
    const std::uint16_t metalMaterial = primitives.addMaterial({
        .albedo = glm::vec3(1.0f, 0.0f, 0.0f),
        .metallic = .3f,
    });
    MetalsphereHit.materialIndex = metalMaterial;

    primitives.shapeList.push_back(MetalsphereHit);


    Raytracer::Sphere glassSphere = Raytracer::Sphere{
           .radius = 70.0f,
           .position = glm::vec3(-100.0f, 0.0f, 0.0f),
       };

    Raytracer::Hittable glassSphereHit = Raytracer::Hittable(glassSphere);

    const std::uint16_t glassMaterial = primitives.addMaterial({
        .albedo = glm::vec3(.8f, .8f, .8f),
        .transmission = .8f,
        .IOR = 1.52
    });
    glassSphereHit.materialIndex = glassMaterial;

    primitives.shapeList.push_back(glassSphereHit);

    Raytracer::Triangle floorTri1 = Raytracer::Triangle{
        .p1 = glm::vec3(-10000.0f, -50.0f, -10000.0f),
        .p2 = glm::vec3(10000.0f, -50.0f, -10000.0f),
        .p3 = glm::vec3(10000.0f, -50.0f, 10000.0f),
    };

    Raytracer::Triangle floorTri2 = Raytracer::Triangle{
        .p1 = glm::vec3(-10000.0f, -50.0f, -10000.0f),
        .p2 = glm::vec3(10000.0f, -50.0f, 10000.0f),
        .p3 = glm::vec3(-10000.0f, -50.0f, 10000.0f),
    };

    Raytracer::Hittable floorHit1 = Raytracer::Hittable(floorTri1);
    const std::uint16_t floorMaterial = primitives.addMaterial({
        .albedo = glm::vec3(0.2f, .6f, .2f),
    });
    floorHit1.materialIndex = floorMaterial;

    Raytracer::Hittable floorHit2 = Raytracer::Hittable(floorTri2);
    floorHit2.materialIndex = floorMaterial;

    primitives.shapeList.push_back(floorHit1);
    primitives.shapeList.push_back(floorHit2);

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
        .camera = cam,
    };

    return SI;

}


void advanceBallScene(Scenes::SceneInfo& si, float dt){
    glm::vec3 moveDir(1.0,0.0f,0.0f);
    float speed = 100.0f;

    for (Raytracer::Hittable& hittable : si.primitives.shapeList) {
        if (si.primitives.materialTable[hittable.materialIndex].transmission < .1f) continue;
        if (hittable.shapeType != Raytracer::SHAPE_SPHERE) continue;
        hittable.shape.sphere.position += moveDir * (speed * dt);
    }

    return;
}
