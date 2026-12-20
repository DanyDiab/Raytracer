#include "AABB.cuh"
#include "Hittable.cuh"
#include "Mesh.hpp"
#include "Transform.hpp"
#include "../Scenes/ScenePrimitives.hpp"

#include <glm/ext/quaternion_float.hpp>
#include <glm/ext/quaternion_transform.hpp>
#include <glm/ext/scalar_constants.hpp>
#include <gtest/gtest.h>

#include <vector>

namespace {

constexpr float kEpsilon = 1.0e-5f;

Raytracer::Triangle UnitTriangle() {
    return Raytracer::Triangle{
        .p1 = glm::vec3(0.0f, 0.0f, 0.0f),
        .p2 = glm::vec3(1.0f, 0.0f, 0.0f),
        .p3 = glm::vec3(0.0f, 1.0f, 0.0f),
        .p1Normal = glm::vec3(0.0f, 0.0f, 1.0f),
        .p2Normal = glm::vec3(0.0f, 0.0f, 1.0f),
        .p3Normal = glm::vec3(0.0f, 0.0f, 1.0f),
        .uv1 = glm::vec2(0.0f),
        .uv2 = glm::vec2(0.0f),
        .uv3 = glm::vec2(0.0f),
        .hasUVs = false
    };
}

Raytracer::Transform MakeTransform(
    const glm::vec3& position,
    const glm::quat& rotation,
    const glm::vec3& scale
) {
    return Raytracer::Transform{
        .position = position,
        .rotation = rotation,
        .scale = scale
    };
}

Raytracer::Transform Identity() {
    return MakeTransform(glm::vec3(0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(1.0f));
}

Mesh::Mesh MeshWith(const Raytracer::Triangle& triangle, const Raytracer::Transform& transform) {
    Mesh::Mesh mesh;
    mesh.hittables.push_back(Raytracer::Hittable{triangle});
    mesh.transform = transform;
    return mesh;
}

Raytracer::Triangle BakeTriangle(const Raytracer::Triangle& triangle, const Raytracer::Transform& transform) {
    Scenes::ScenePrimitives primitives;
    Mesh::addMeshToScene(MeshWith(triangle, transform), &primitives);
    EXPECT_EQ(primitives.shapeList.size(), 1u);
    return primitives.shapeList.front().shape.triangle;
}

void ExpectVec3Near(const glm::vec3& actual, const glm::vec3& expected) {
    EXPECT_NEAR(actual.x, expected.x, kEpsilon);
    EXPECT_NEAR(actual.y, expected.y, kEpsilon);
    EXPECT_NEAR(actual.z, expected.z, kEpsilon);
}

} // namespace

TEST(TransformTests, TranslationMovesVerticesAndKeepsNormals) {
    const Raytracer::Triangle baked = BakeTriangle(
        UnitTriangle(),
        MakeTransform(glm::vec3(2.0f, -3.0f, 5.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(1.0f))
    );

    ExpectVec3Near(baked.p1, glm::vec3(2.0f, -3.0f, 5.0f));
    ExpectVec3Near(baked.p2, glm::vec3(3.0f, -3.0f, 5.0f));
    ExpectVec3Near(baked.p3, glm::vec3(2.0f, -2.0f, 5.0f));
    ExpectVec3Near(baked.p1Normal, glm::vec3(0.0f, 0.0f, 1.0f));
}

TEST(TransformTests, RotationMovesVerticesAndRotatesNormals) {
    // 90 degrees about +Y maps +X to -Z and +Z to +X.
    const glm::quat rotation = glm::angleAxis(glm::half_pi<float>(), glm::vec3(0.0f, 1.0f, 0.0f));
    const Raytracer::Triangle baked = BakeTriangle(
        UnitTriangle(),
        MakeTransform(glm::vec3(0.0f), rotation, glm::vec3(1.0f))
    );

    ExpectVec3Near(baked.p2, glm::vec3(0.0f, 0.0f, -1.0f));
    ExpectVec3Near(baked.p3, glm::vec3(0.0f, 1.0f, 0.0f));
    ExpectVec3Near(baked.p1Normal, glm::vec3(1.0f, 0.0f, 0.0f));
}

TEST(TransformTests, UniformScaleScalesVerticesAndKeepsNormalDirection) {
    const Raytracer::Triangle baked = BakeTriangle(
        UnitTriangle(),
        MakeTransform(glm::vec3(0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(3.0f))
    );

    ExpectVec3Near(baked.p2, glm::vec3(3.0f, 0.0f, 0.0f));
    ExpectVec3Near(baked.p3, glm::vec3(0.0f, 3.0f, 0.0f));
    ExpectVec3Near(baked.p1Normal, glm::vec3(0.0f, 0.0f, 1.0f));
}

TEST(TransformTests, NonUniformScaleKeepsNormalPerpendicularToSurface) {
    // A tilted surface: its normal is not axis-aligned, so applying the plain
    // matrix instead of the inverse-transpose would leave the normal non-perpendicular.
    Raytracer::Triangle triangle = UnitTriangle();
    triangle.p1Normal = glm::normalize(glm::vec3(1.0f, 0.0f, 1.0f));
    triangle.p2Normal = triangle.p1Normal;
    triangle.p3Normal = triangle.p1Normal;
    triangle.p2 = glm::vec3(1.0f, 0.0f, -1.0f);
    triangle.p3 = glm::vec3(0.0f, 1.0f, 0.0f);

    const Raytracer::Transform transform =
        MakeTransform(glm::vec3(0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(4.0f, 1.0f, 1.0f));
    const Raytracer::Triangle baked = BakeTriangle(triangle, transform);

    const glm::vec3 edgeA = baked.p2 - baked.p1;
    const glm::vec3 edgeB = baked.p3 - baked.p1;
    EXPECT_NEAR(glm::dot(baked.p1Normal, edgeA), 0.0f, kEpsilon);
    EXPECT_NEAR(glm::dot(baked.p1Normal, edgeB), 0.0f, kEpsilon);
    EXPECT_NEAR(glm::length(baked.p1Normal), 1.0f, kEpsilon);
}

TEST(TransformTests, NonUniformScaleStretchesAlongItsAxis) {
    const Raytracer::Triangle baked = BakeTriangle(
        UnitTriangle(),
        MakeTransform(glm::vec3(0.0f), glm::quat(1.0f, 0.0f, 0.0f, 0.0f), glm::vec3(1.0f, 5.0f, 1.0f))
    );

    ExpectVec3Near(baked.p2, glm::vec3(1.0f, 0.0f, 0.0f));
    ExpectVec3Near(baked.p3, glm::vec3(0.0f, 5.0f, 0.0f));
}

TEST(TransformTests, BakedBoundsEncloseTransformedVertices) {
    const Raytracer::Transform transform = MakeTransform(
        glm::vec3(1.0f, 2.0f, 3.0f),
        glm::angleAxis(glm::quarter_pi<float>(), glm::vec3(0.0f, 0.0f, 1.0f)),
        glm::vec3(2.0f, 0.5f, 1.0f)
    );
    const Raytracer::Triangle baked = BakeTriangle(UnitTriangle(), transform);

    const BVH::AABB bounds({Raytracer::Hittable{baked}});

    for (const glm::vec3& vertex : {baked.p1, baked.p2, baked.p3}) {
        EXPECT_LE(bounds.bounds.min.x, vertex.x + kEpsilon);
        EXPECT_LE(bounds.bounds.min.y, vertex.y + kEpsilon);
        EXPECT_LE(bounds.bounds.min.z, vertex.z + kEpsilon);
        EXPECT_GE(bounds.bounds.max.x, vertex.x - kEpsilon);
        EXPECT_GE(bounds.bounds.max.y, vertex.y - kEpsilon);
        EXPECT_GE(bounds.bounds.max.z, vertex.z - kEpsilon);
    }
}

TEST(TransformTests, IdentityTransformLeavesTriangleUnchanged) {
    const Raytracer::Triangle source = UnitTriangle();
    const Raytracer::Triangle baked = BakeTriangle(source, Identity());

    ExpectVec3Near(baked.p1, source.p1);
    ExpectVec3Near(baked.p2, source.p2);
    ExpectVec3Near(baked.p3, source.p3);
    ExpectVec3Near(baked.p1Normal, source.p1Normal);
}
