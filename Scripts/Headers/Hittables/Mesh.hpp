#pragma once

#include <vector>
#include "../Hittables/Hittable.cuh"
#include "../Util/Transform.hpp"
#include "../Scenes/ScenePrimitives.hpp"

namespace Mesh{
    struct Mesh{
        std::vector<Raytracer::Hittable> hittables;
        Raytracer::Transform transform;
    };


    void addMeshToScene(Mesh mesh, Scenes::ScenePrimitives* primitives);
}
