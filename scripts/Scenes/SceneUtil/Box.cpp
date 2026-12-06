#include "../../headers/Scenes/SceneUtil/SceneUtil.hpp"
#include "../../headers/Materials/Material.hpp"
#include "Transform.hpp"
#include "Triangle.cuh"
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/ext/vector_float4.hpp>
#include <vector>

namespace SceneUtil{

    static Raytracer::Triangle makeTri(const std::vector<glm::vec4>& verticies, int a, int b, int c){
        return Raytracer::Triangle{
            .p1 = glm::vec3(verticies[a]),
            .p2 = glm::vec3(verticies[b]),
            .p3 = glm::vec3(verticies[c]),
        };
    }

    std::vector<Raytracer::Triangle> createBox(Raytracer::Transform transform, Raytracer::Material mat){

        std::vector<glm::vec4> verticies = {
                glm::vec4(-1, -1, -1, 1),
                glm::vec4(-1, -1,  1, 1),
                glm::vec4(-1,  1, -1, 1),
                glm::vec4(-1,  1,  1, 1),
                glm::vec4( 1, -1, -1, 1),
                glm::vec4( 1, -1,  1, 1),
                glm::vec4( 1,  1, -1, 1),
                glm::vec4( 1,  1,  1, 1),
        };

        glm::mat4x4 modelMat = transform.GetModelMatrix();

        for(auto& vertex : verticies){

            vertex = modelMat * vertex;
        }

        std::vector<Raytracer::Triangle> tris;

        // -X face
        tris.push_back(makeTri(verticies, 0, 3, 2));
        tris.push_back(makeTri(verticies, 0, 1, 3));
        // +X face
        tris.push_back(makeTri(verticies, 4, 7, 5));
        tris.push_back(makeTri(verticies, 4, 6, 7));
        // -Y face
        tris.push_back(makeTri(verticies, 0, 5, 1));
        tris.push_back(makeTri(verticies, 0, 4, 5));
        // +Y face
        tris.push_back(makeTri(verticies, 2, 7, 6));
        tris.push_back(makeTri(verticies, 2, 3, 7));
        // -Z face
        tris.push_back(makeTri(verticies, 0, 6, 4));
        tris.push_back(makeTri(verticies, 0, 2, 6));
        // +Z face
        tris.push_back(makeTri(verticies, 1, 7, 3));
        tris.push_back(makeTri(verticies, 1, 5, 7));

        return tris;
    }
}
