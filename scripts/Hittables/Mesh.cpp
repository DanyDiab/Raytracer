

#include <vector>
#include "../headers/Hittables/Triangle.cuh"
#include "../headers/Hittables/Hittable.cuh"
#include "../headers/Util/Transform.hpp"
#include "../headers/Hittables/Mesh.hpp"

#include <glm/geometric.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/matrix.hpp>


// this will transform the points according to the mesh struct info, then add to the list
void Mesh::addMeshToScene(Mesh mesh, Scenes::ScenePrimitives* primitives){
    if (primitives == nullptr) {
        return;
    }

    Raytracer::Transform trans = mesh.transform;

    glm::mat4 modelMatrix = trans.GetModelMatrix();
    const glm::mat3 normalTransform =
        glm::transpose(glm::inverse(glm::mat3(modelMatrix)));
    for (Raytracer::Hittable hit : mesh.hittables) {
        if (hit.shapeType != Raytracer::SHAPE_TRIANGLE) {
            continue;
        }

        Raytracer::Triangle& triangle = hit.shape.triangle;
        triangle.p1 = glm::vec3(modelMatrix * glm::vec4(triangle.p1, 1.0f));
        triangle.p2 = glm::vec3(modelMatrix * glm::vec4(triangle.p2, 1.0f));
        triangle.p3 = glm::vec3(modelMatrix * glm::vec4(triangle.p3, 1.0f));
        if (glm::dot(triangle.p1Normal, triangle.p1Normal) > 0.0f) {
            triangle.p1Normal = glm::normalize(normalTransform * triangle.p1Normal);
        }
        if (glm::dot(triangle.p2Normal, triangle.p2Normal) > 0.0f) {
            triangle.p2Normal = glm::normalize(normalTransform * triangle.p2Normal);
        }
        if (glm::dot(triangle.p3Normal, triangle.p3Normal) > 0.0f) {
            triangle.p3Normal = glm::normalize(normalTransform * triangle.p3Normal);
        }
        primitives->shapeList.push_back(hit);
    }
}
