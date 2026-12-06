#include "../../headers/Hittables/Hittable.cuh"
#include "../../headers/Hittables/Triangle.cuh"
#include "../../headers/Materials/Material.hpp"
#include "../../headers/Scenes/SceneUtil/SceneUtil.hpp"

#include <glm/vec3.hpp>
#include <vector>

namespace SceneUtil{

void createCornellBox(float width, float zOffset, Scenes::ScenePrimitives& primitives){

    float half = width / 2.0f;

    glm::vec3 lbf(-half, -half, zOffset - width);
    glm::vec3 lbn(-half, -half, zOffset);
    glm::vec3 ltf(-half,  half, zOffset - width);
    glm::vec3 ltn(-half,  half, zOffset);

    glm::vec3 rbf( half, -half, zOffset - width);
    glm::vec3 rbn( half, -half, zOffset);
    glm::vec3 rtf( half,  half, zOffset - width);
    glm::vec3 rtn( half,  half, zOffset);

    Raytracer::Material red{
        .albedo = glm::vec3(0.65f, 0.05f, 0.05f),
    };

    Raytracer::Material green{
        .albedo = glm::vec3(0.12f, 0.45f, 0.15f),
    };

    Raytracer::Material white{
        .albedo = glm::vec3(0.9f, 0.85f, 0.75f),
    };
//rgb(215, 197, 131)

glm::vec3 lightColor = glm::vec3(215.0f / 255.0f, 197.0f/ 255.0f, 131.0f/255.0f);
float lightMult = 2.0f;
    Raytracer::Material light{
        .albedo = lightColor,
        .emittedColor = lightColor * lightMult,
    };

    const std::uint16_t redIndex = primitives.addMaterial(red);
    const std::uint16_t greenIndex = primitives.addMaterial(green);
    const std::uint16_t whiteIndex = primitives.addMaterial(white);
    const std::uint16_t lightIndex = primitives.addMaterial(light);

    // left wall (red)
    Raytracer::Hittable leftT1 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = lbn, .p2 = lbf, .p3 = ltn });
    Raytracer::Hittable leftT2 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = lbf, .p2 = ltf, .p3 = ltn });
    leftT1.materialIndex = greenIndex;
    leftT2.materialIndex = greenIndex;

    // right wall (green)
    Raytracer::Hittable rightT1 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = rbf, .p2 = rbn, .p3 = rtf });
    Raytracer::Hittable rightT2 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = rbn, .p2 = rtn, .p3 = rtf });
    rightT1.materialIndex = redIndex;
    rightT2.materialIndex = redIndex;

    // floor
    Raytracer::Hittable floorT1 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = lbn, .p2 = rbn, .p3 = lbf });
    Raytracer::Hittable floorT2 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = rbn, .p2 = rbf, .p3 = lbf });
    floorT1.materialIndex = whiteIndex;
    floorT2.materialIndex = whiteIndex;

    // ceiling
    Raytracer::Hittable ceilT1 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = ltf, .p2 = rtf, .p3 = ltn });
    Raytracer::Hittable ceilT2 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = rtf, .p2 = rtn, .p3 = ltn });
    ceilT1.materialIndex = whiteIndex;
    ceilT2.materialIndex = whiteIndex;

    // back wall
    Raytracer::Hittable backT1 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = lbf, .p2 = rbf, .p3 = ltf });
    Raytracer::Hittable backT2 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = rbf, .p2 = rtf, .p3 = ltf });
    backT1.materialIndex = whiteIndex;
    backT2.materialIndex = whiteIndex;

    float lightHalf = width / 5.0f;
    float lightZCenter = zOffset - width / 2.0f;
    float lightY = half - 0.001f;

    glm::vec3 llf(-lightHalf, lightY, lightZCenter - lightHalf);
    glm::vec3 llb(-lightHalf, lightY, lightZCenter + lightHalf);
    glm::vec3 lrf( lightHalf, lightY, lightZCenter - lightHalf);
    glm::vec3 lrb( lightHalf, lightY, lightZCenter + lightHalf);

    Raytracer::Hittable lightT1 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = llf, .p2 = lrf, .p3 = llb });
    Raytracer::Hittable lightT2 = Raytracer::Hittable(Raytracer::Triangle{ .p1 = lrf, .p2 = lrb, .p3 = llb });
    lightT1.materialIndex = lightIndex;
    lightT2.materialIndex = lightIndex;

    primitives.shapeList.push_back(lightT1);
    primitives.shapeList.push_back(lightT2);

    primitives.shapeList.push_back(leftT1);
    primitives.shapeList.push_back(leftT2);
    primitives.shapeList.push_back(rightT1);
    primitives.shapeList.push_back(rightT2);
    primitives.shapeList.push_back(floorT1);
    primitives.shapeList.push_back(floorT2);
    primitives.shapeList.push_back(ceilT1);
    primitives.shapeList.push_back(ceilT2);
    primitives.shapeList.push_back(backT1);
    primitives.shapeList.push_back(backT2);
}
}
