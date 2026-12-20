#pragma once

#include "../../Hittables/Hittable.cuh"
#include "../../Hittables/Triangle.cuh"
#include "../../Materials/Material.hpp"
#include "../../Util/Transform.hpp"
#include "../ScenePrimitives.hpp"

#include <vector>

namespace SceneUtil{
    std::vector<Raytracer::Triangle> createBox(Raytracer::Transform transform, Raytracer::Material mat);
    void createCornellBox(float width, float zOffset, Scenes::ScenePrimitives& primitives);
}
