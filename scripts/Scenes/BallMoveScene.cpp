#include "../headers/Scenes/SceneLoader.hpp"
#include "../headers/Camera/Camera.hpp"
#include "../headers/Hittables/Mesh.hpp"
#include "../headers/Util/ObjReader.hpp"
#include "Hittable.cuh"
#include "Sphere.cuh"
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

    std::vector<Raytracer::Hittable> shapeList;

    Raytracer::Sphere Metalsphere = Raytracer::Sphere{
        .radius = 50.0f,
        .position = glm::vec3(0.0f, 0.0f, 70.0f),
    };

    Raytracer::Hittable MetalsphereHit = Raytracer::Hittable(Metalsphere);
    MetalsphereHit.mat = {
        .albedo = glm::vec3(1.0f, 0.0f, 0.0f),
        .metallic = .3f,
    };

    shapeList.push_back(MetalsphereHit);


    Raytracer::Sphere glassSphere = Raytracer::Sphere{
           .radius = 70.0f,
           .position = glm::vec3(-100.0f, 0.0f, 0.0f),
       };

    Raytracer::Hittable glassSphereHit = Raytracer::Hittable(glassSphere);

    glassSphereHit.mat = {
        .albedo = glm::vec3(.8f, .8f, .8f),
        .transmission = .8f,
        .IOR = 1.52
    };

    shapeList.push_back(glassSphereHit);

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
    floorHit1.mat = {
        .albedo = glm::vec3(0.2f, .6f, .2f),
    };

    Raytracer::Hittable floorHit2 = Raytracer::Hittable(floorTri2);
    floorHit2.mat = {
        .albedo = glm::vec3(0.2f, .6f, .2f),
    };

    shapeList.push_back(floorHit1);
    shapeList.push_back(floorHit2);

    Raytracer::Sphere sun = Raytracer::Sphere{
        .radius = 5000.0f,
        .position = glm::vec3(0.0f, 10000.0f, 0.0f),
    };

    Raytracer::Hittable sunHit = Raytracer::Hittable(sun);
    sunHit.mat = {
        .albedo = glm::vec3(1.0f),
        .emittedColor = glm::vec3(1.0f)
    };

    shapeList.push_back(sunHit);

    Scenes::SceneInfo SI{
        .shapeList = shapeList,
        .viewport = vi,
        .camera = cam,
    };

    return SI;

}


void advanceBallScene(Scenes::SceneInfo& si, float dt){
    glm::vec3 moveDir(1.0,0.0f,0.0f);
    float speed = 100.0f;

    for(int i = 0; i < si.shapeList.size(); i++){
        Raytracer::Hittable curr = si.shapeList.at(i);
        if(curr.mat.transmission < .1f) continue;
        si.shapeList[i].shape.sphere.position += moveDir * (speed * dt);
    }

    return;
}
