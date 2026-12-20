#include "AABB.cuh"
#include "Hittable.cuh"

#include <gtest/gtest.h>

#include <vector>

namespace {

Raytracer::Triangle MakeTriangle() {
    return Raytracer::Triangle{
        .p1 = glm::vec3(-4.0f, 0.0f, 1.0f),
        .p2 = glm::vec3(2.0f, 5.0f, -1.0f),
        .p3 = glm::vec3(0.0f, -3.0f, 4.0f),
        .p1Normal = glm::vec3(0.0f),
        .p2Normal = glm::vec3(0.0f),
        .p3Normal = glm::vec3(0.0f),
        .uv1 = glm::vec2(0.0f),
        .uv2 = glm::vec2(0.0f),
        .uv3 = glm::vec2(0.0f),
        .hasUVs = false
    };
}

} // namespace

TEST(AabbBoundsTests, CombinesTriangleAndSphereBounds) {
    Raytracer::Hittable sphere{Raytracer::Sphere{
        .radius = 2.0f,
        .position = glm::vec3(1.0f, -2.0f, 3.0f)
    }};
    Raytracer::Hittable triangle{MakeTriangle()};

    const BVH::AABB bounds({sphere, triangle});

    EXPECT_EQ(bounds.bounds.min, glm::vec3(-4.0f, -4.0f, -1.0f));
    EXPECT_EQ(bounds.bounds.max, glm::vec3(3.0f, 5.0f, 5.0f));
}
