#include "../headers/Scenes/SceneLoader.hpp"
#include "../headers/Scenes/SceneUtil.hpp"
#include "../headers/Scenes/ModelCornellBoxScene.hpp"
#include "../headers/Camera/Camera.hpp"
#include "../headers/Hittables/Hittable.cuh"
#include "../headers/Hittables/Mesh.hpp"
#include "../headers/Util/ObjReader.hpp"

#include <algorithm>
#include <limits>
#include <vector>
#include <glm/common.hpp>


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
        .SamplesPerPixel = 1000,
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

    std::vector<Raytracer::Triangle> meshTris = FileOps::ReadInObj("./models/rat.obj");
    if (!meshTris.empty()) {
        Raytracer::Transform meshTrans;
        meshTrans.rotation = glm::quat(glm::vec3(0.0f, glm::radians(90.0f), 0.0f));

        // Bound the rotated model so placement and scaling account for its orientation.
        const float infinity = std::numeric_limits<float>::infinity();
        glm::vec3 boundsMin(infinity);
        glm::vec3 boundsMax(-infinity);

        auto includePoint = [&boundsMin, &boundsMax](const glm::vec3& point) {
            boundsMin = glm::min(boundsMin, point);
            boundsMax = glm::max(boundsMax, point);
        };

        for (const Raytracer::Triangle& tri : meshTris) {
            includePoint(meshTrans.rotation * tri.p1);
            includePoint(meshTrans.rotation * tri.p2);
            includePoint(meshTrans.rotation * tri.p3);
        }

        const glm::vec3 modelExtent = boundsMax - boundsMin;
        const float largestExtent = std::max({modelExtent.x, modelExtent.y, modelExtent.z});

        if (largestExtent > 0.0f) {
            // Fit the model to about one tenth of the Cornell box's width.
            const float targetExtent = boxWidth * 0.5f;
            meshTrans.scale = glm::vec3(targetExtent / largestExtent);

            const glm::vec3 modelCenter = (boundsMin + boundsMax) * 0.5f;
            const float floorY = -boxWidth * 0.5f;
            const float boxCenterZ = boxZOffset - boxWidth * 0.5f;

            meshTrans.position = glm::vec3(
                -modelCenter.x * meshTrans.scale.x,
                floorY - boundsMin.y * meshTrans.scale.y,
                boxCenterZ - modelCenter.z * meshTrans.scale.z
            );

            Mesh::Mesh mesh;
            mesh.triangles = meshTris;
            mesh.transform = meshTrans;
            mesh.mat = {
                .albedo = glm::vec3(0.9f, .2f, .2f),
                .metallic = .3f,
            };

            Mesh::addMeshToScene(mesh, &shapeList);
        }
    }

    Scenes::SceneInfo SI{
        .shapeList = shapeList,
        .viewport = vi,
        .camera = cam,
    };

    return SI;
}
