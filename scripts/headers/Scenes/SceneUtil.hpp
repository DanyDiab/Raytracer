#pragma once

#include "../Hittables/Hittable.cuh"
#include "../Hittables/Triangle.cuh"
#include "../Hittables/Material.hpp"
#include "../Util/Transform.hpp"

#include <vector>

namespace SceneUtil{
    std::vector<Raytracer::Triangle> createBox(Raytracer::Transform transform, Raytracer::Material mat);
    std::vector<Raytracer::Hittable> createCornellBox(float width, float zOffset);
}
