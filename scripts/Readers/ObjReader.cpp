#include "../headers/Readers/ModelReader.hpp"
#include "Hittable.cuh"

#include <array>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
struct ObjVertexReference {
    int position = 0;
    int normal = 0;
};

int ResolveObjIndex(int index, std::size_t count) {
    if (index > 0) {
        return index - 1;
    }
    if (index < 0) {
        return static_cast<int>(count) + index;
    }
    return -1;
}

ObjVertexReference ParseVertexReference(const std::string& token) {
    ObjVertexReference reference;
    std::stringstream stream(token);
    std::string component;

    if (std::getline(stream, component, '/')) {
        reference.position = std::stoi(component);
    }
    if (std::getline(stream, component, '/') && std::getline(stream, component, '/')
        && !component.empty()) {
        reference.normal = std::stoi(component);
    }

    return reference;
}
}

std::vector<Raytracer::Hittable> FileOps::ModelReader::ReadInObj(const std::string& filePath) {
    std::ifstream objFile(filePath);
    std::vector<Raytracer::Hittable> triangles;

    if (!objFile.is_open()) {
        std::cerr << "Could not open OBJ file at " << filePath << '\n';
        return triangles;
    }

    std::vector<glm::vec3> vertices;
    std::vector<glm::vec3> normals;
    std::string line;

    while (std::getline(objFile, line)) {
        std::stringstream lineStream(line);
        std::string prefix;
        lineStream >> prefix;

        if (prefix == "v" || prefix == "vn") {
            glm::vec3 value{};
            if (lineStream >> value.x >> value.y >> value.z) {
                (prefix == "v" ? vertices : normals).push_back(value);
            }
            continue;
        }

        if (prefix != "f") {
            continue;
        }

        std::vector<ObjVertexReference> face;
        std::string token;
        while (lineStream >> token) {
            face.push_back(ParseVertexReference(token));
        }
        if (face.size() < 3) {
            continue;
        }

        // Triangulate polygon faces as a fan.
        for (std::size_t corner = 1; corner + 1 < face.size(); ++corner) {
            const std::array<ObjVertexReference, 3> refs = {
                face[0], face[corner], face[corner + 1]
            };
            Raytracer::Triangle triangle{};
            std::array<glm::vec3*, 3> positions = {
                &triangle.p1, &triangle.p2, &triangle.p3
            };
            std::array<glm::vec3*, 3> vertexNormals = {
                &triangle.p1Normal, &triangle.p2Normal, &triangle.p3Normal
            };

            bool validFace = true;
            bool hasAllNormals = true;
            for (std::size_t i = 0; i < refs.size(); ++i) {
                const int positionIndex = ResolveObjIndex(refs[i].position, vertices.size());
                if (positionIndex < 0 || static_cast<std::size_t>(positionIndex) >= vertices.size()) {
                    validFace = false;
                    break;
                }
                *positions[i] = vertices[static_cast<std::size_t>(positionIndex)];

                const int normalIndex = ResolveObjIndex(refs[i].normal, normals.size());
                if (normalIndex < 0 || static_cast<std::size_t>(normalIndex) >= normals.size()) {
                    hasAllNormals = false;
                } else {
                    *vertexNormals[i] = normals[static_cast<std::size_t>(normalIndex)];
                }
            }

            if (!validFace) {
                continue;
            }
            if (!hasAllNormals) {
                triangle.p1Normal = glm::vec3(0.0f);
                triangle.p2Normal = glm::vec3(0.0f);
                triangle.p3Normal = glm::vec3(0.0f);
            }
            Raytracer::Hittable hittable(triangle);
            // Scene mesh insertion may replace this with its scene material.
            hittable.materialIndex = 0;
            triangles.push_back(hittable);
        }
    }

    return triangles;
}
