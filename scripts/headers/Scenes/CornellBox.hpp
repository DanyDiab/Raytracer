#pragma once

#include "../Hittables/Hittable.cuh"

#include <vector>

std::vector<Raytracer::Hittable> createCornellBox(float width, float zOffset);
