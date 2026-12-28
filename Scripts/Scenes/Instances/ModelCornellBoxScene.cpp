#include "../../headers/Scenes/SceneLoader.hpp"
#include "../../headers/Scenes/SceneUtil/SceneUtil.hpp"
#include "../../headers/Scenes/Instances/ModelCornellBoxScene.hpp"
#include "../../headers/Camera/Camera.hpp"
#include "../../headers/Hittables/Hittable.cuh"
#include "../../headers/Hittables/Mesh.hpp"
#include "../../headers/Hittables/Sphere.cuh"
#include "../../headers/Readers/ModelReader.hpp"

#include <algorithm>
#include <glm/trigonometric.hpp>
#include <limits>
#include <utility>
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

    Raytracer::Sphere metallicSphere{
        .radius = boxWidth * 0.2f,
        .position = glm::vec3(
            -boxWidth * 0.35f,
            boxWidth * 0.5f - (boxWidth / 2),
            boxZOffset - boxWidth * 0.7f
        ),
    };

    Raytracer::Hittable metallicSphereHit(metallicSphere);
    const std::uint16_t metallicMaterial = primitives.addMaterial({
        .albedo = glm::vec3(1.0f, 1.0f, 1.0f),
        .metallic = 1.0f,
    });
    metallicSphereHit.materialIndex = metallicMaterial;
    primitives.shapeList.push_back(metallicSphereHit);

    Scenes::ScenePrimitives sp = FileOps::ModelReader::ReadModel("./Models/WetFloorSign_01.glb");
    const std::size_t modelMaterialOffset = primitives.materialTable.size();
    const std::size_t modelImageOffset = primitives.imageTable.size();
    primitives.imageTable.insert(
        primitives.imageTable.end(),
        sp.imageTable.begin(),
        sp.imageTable.end()
    );

    const std::size_t modelTextureOffset = primitives.textureTable.size();
    for (Raytracer::Texture texture : sp.textureTable) {
        if (texture.imageIndex >= 0) {
            texture.imageIndex += static_cast<std::int32_t>(modelImageOffset);
        }
        primitives.textureTable.push_back(texture);
    }

    for (const Raytracer::Material& material : sp.materialTable) {
        Raytracer::Material adjustedMaterial = material;
        if (adjustedMaterial.baseColorTextureIndex >= 0) {
            adjustedMaterial.baseColorTextureIndex +=
                static_cast<std::int32_t>(modelTextureOffset);
        }
        primitives.addMaterial(adjustedMaterial);
    }

    for (Raytracer::Hittable& hittable : sp.shapeList) {
        if (hittable.materialIndex < sp.materialTable.size()) {
            hittable.materialIndex = static_cast<std::uint16_t>(
                modelMaterialOffset + hittable.materialIndex
            );
        }
    }

    std::size_t animatedMeshStartIndex = 0;
    std::size_t animatedMeshCount = 0;
    glm::vec3 animatedMeshPivot(0.0f);

    if (!sp.shapeList.empty()) {
        Raytracer::Transform meshTrans;
        meshTrans.rotation = glm::quat(glm::vec3(0.0f, glm::radians(-70.0f), 0.0f));

        // Bound the rotated model so placement and scaling account for its orientation.
        const float infinity = std::numeric_limits<float>::infinity();
        glm::vec3 boundsMin(infinity);
        glm::vec3 boundsMax(-infinity);

        auto includePoint = [&boundsMin, &boundsMax](const glm::vec3& point) {
            boundsMin = glm::min(boundsMin, point);
            boundsMax = glm::max(boundsMax, point);
        };

        for (const Raytracer::Hittable& hittable : sp.shapeList) {
            if (hittable.shapeType != Raytracer::SHAPE_TRIANGLE) {
                continue;
            }
            const Raytracer::Triangle& tri = hittable.shape.triangle;
            includePoint(meshTrans.rotation * tri.p1);
            includePoint(meshTrans.rotation * tri.p2);
            includePoint(meshTrans.rotation * tri.p3);
        }

        const glm::vec3 modelExtent = boundsMax - boundsMin;
        const float largestExtent = std::max({modelExtent.x, modelExtent.y, modelExtent.z});

        const float sizeModifier = .7f;
        if (largestExtent > 0.0f) {
            // Fit the model to about one tenth of the Cornell box's width.
            const float targetExtent = boxWidth * sizeModifier;
            meshTrans.scale = glm::vec3(targetExtent / largestExtent);

            const glm::vec3 modelCenter = (boundsMin + boundsMax) * 0.5f;
            const float floorY = -boxWidth * 0.5f;
            const float boxCenterZ = boxZOffset - boxWidth * 0.5f;

            meshTrans.position = glm::vec3(
                -modelCenter.x * meshTrans.scale.x,
                floorY - boundsMin.y * meshTrans.scale.y,
                boxCenterZ - modelCenter.z * meshTrans.scale.z
            );

            animatedMeshStartIndex = primitives.shapeList.size();
            animatedMeshCount = sp.shapeList.size();
            animatedMeshPivot = meshTrans.position + modelCenter * meshTrans.scale;

            Mesh::Mesh mesh;
            mesh.hittables = sp.shapeList;
            mesh.transform = meshTrans;

            Mesh::addMeshToScene(mesh, &primitives);
        }
    }

    Scenes::SceneInfo SI{
        .primitives = std::move(primitives),
        .viewport = vi,
        .camera = cam,
        .animatedMeshStartIndex = animatedMeshStartIndex,
        .animatedMeshCount = animatedMeshCount,
        .animatedMeshPivot = animatedMeshPivot,
    };

    return SI;
}
