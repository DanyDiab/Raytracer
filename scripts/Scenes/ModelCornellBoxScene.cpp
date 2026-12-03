#include "../headers/Scenes/SceneLoader.hpp"
#include "../headers/Scenes/SceneUtil.hpp"
#include "../headers/Scenes/ModelCornellBoxScene.hpp"
#include "../headers/Camera/Camera.hpp"
#include "../headers/Hittables/Hittable.cuh"
#include "../headers/Hittables/Mesh.hpp"
#include "../headers/Util/ObjReader.hpp"

#include <algorithm>
#include <vector>


Scenes::SceneInfo LoadModelCornellBoxScene(){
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
        .SamplesPerPixel = 5,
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

    std::vector<Raytracer::Hittable> shapeList = SceneUtil::createCornellBox(boxWidth, boxZOffset);

    std::vector<Raytracer::Triangle> meshTris = FileOps::ReadInObj("./models/monkey.obj");

    Mesh::Mesh mesh;
    mesh.triangles = meshTris;

    Raytracer::Transform meshTrans;

    meshTrans.rotation = glm::quat(glm::vec3(0.0f, glm::radians(20.0f), 0.0f));
    meshTrans.scale = glm::vec3(1200.0f);

    float lowestY = meshTris.front().p1.y;
    for(const Raytracer::Triangle& tri : meshTris){
        lowestY = std::min({lowestY, tri.p1.y, tri.p2.y, tri.p3.y});
    }

    float floorY = -boxWidth / 2.0f;
    meshTrans.position = glm::vec3(-200.0f, floorY - lowestY * meshTrans.scale.y, -boxWidth / 2.0f - 450.0f);

    mesh.transform = meshTrans;

    mesh.mat = {
        .albedo = glm::vec3(0.9f, 0.85f, 0.75f),
        .metallic = 1.0f,
    };

    Mesh::addMeshToScene(mesh, &shapeList);

    Scenes::SceneInfo SI{
        .shapeList = shapeList,
        .viewport = vi,
        .camera = cam,
    };

    return SI;
}
