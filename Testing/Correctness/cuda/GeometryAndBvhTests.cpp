#include "CudaTestHelper.cuh"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <random>
#include <vector>

namespace {

class CudaDeviceTest : public ::testing::Test {
protected:
    void SetUp() override {
        if (!Testing::CudaTest::DeviceAvailable()) {
            GTEST_SKIP() << "CUDA correctness test requires a CUDA runtime device";
        }
    }
};

BVH::AABB UnitBox() {
    BVH::AABB aabb;
    aabb.bounds = {
        glm::vec3(-1.0f, -1.0f, -1.0f),
        glm::vec3(1.0f, 1.0f, 1.0f)
    };
    return aabb;
}

Raytracer::Triangle UnitTriangle() {
    return Raytracer::Triangle{
        .p1 = glm::vec3(0.0f, 0.0f, 0.0f),
        .p2 = glm::vec3(1.0f, 0.0f, 0.0f),
        .p3 = glm::vec3(0.0f, 1.0f, 0.0f),
        .p1Normal = glm::vec3(0.0f),
        .p2Normal = glm::vec3(0.0f),
        .p3Normal = glm::vec3(0.0f),
        .uv1 = glm::vec2(0.0f, 0.0f),
        .uv2 = glm::vec2(1.0f, 0.0f),
        .uv3 = glm::vec2(0.0f, 1.0f),
        .hasUVs = true
    };
}

Raytracer::Hittable MakeSphere(
    const glm::vec3& position,
    float radius,
    std::uint16_t materialIndex
) {
    Raytracer::Hittable sphere{Raytracer::Sphere{radius, position}};
    sphere.materialIndex = materialIndex;
    return sphere;
}

Raytracer::Hittable MakeTriangleHittable(std::uint16_t materialIndex) {
    Raytracer::Hittable triangle{UnitTriangle()};
    triangle.materialIndex = materialIndex;
    return triangle;
}

std::vector<Raytracer::Material> Materials() {
    return std::vector<Raytracer::Material>(4);
}

void ExpectEquivalentHits(
    const Raytracer::HitRecord& bvhHit,
    const Raytracer::HitRecord& bruteForceHit
) {
    const bool bvhMissed = bvhHit.hitDistance < 0.0f;
    const bool bruteForceMissed = bruteForceHit.hitDistance < 0.0f;
    ASSERT_EQ(bvhMissed, bruteForceMissed);
    if (bvhMissed) {
        return;
    }

    EXPECT_NEAR(bvhHit.hitDistance, bruteForceHit.hitDistance, 1.0e-5f);
    EXPECT_EQ(bvhHit.matIndex, bruteForceHit.matIndex);
    EXPECT_NEAR(glm::length(bvhHit.normal - bruteForceHit.normal), 0.0f, 1.0e-5f);
    EXPECT_NEAR(glm::length(bvhHit.uv - bruteForceHit.uv), 0.0f, 1.0e-5f);
    EXPECT_EQ(bvhHit.hasBarycentrics, bruteForceHit.hasBarycentrics);
    if (bvhHit.hasBarycentrics) {
        EXPECT_NEAR(
            glm::length(bvhHit.barycentric - bruteForceHit.barycentric),
            0.0f,
            1.0e-5f
        );
    }
}

void CompareBvhAndBruteForce(
    const std::vector<Raytracer::Hittable>& shapes,
    const std::vector<Raytracer::Ray>& rays
) {
    const BVH::BVH bvh(shapes);
    const auto materials = Materials();

    for (const Raytracer::Ray& ray : rays) {
        const Raytracer::HitRecord bvhHit =
            Testing::CudaTest::TraceBvh(bvh, ray, materials);
        const Raytracer::HitRecord bruteForceHit =
            Testing::CudaTest::TraceBruteForce(shapes, ray);
        ExpectEquivalentHits(bvhHit, bruteForceHit);
    }
}

} // namespace

TEST_F(CudaDeviceTest, AabbReportsNearestEntryDistance) {
    const float distance = Testing::CudaTest::AabbRayDistance(
        UnitBox(),
        Raytracer::Ray(glm::vec3(0.0f, 0.0f, 3.0f), glm::vec3(0.0f, 0.0f, -1.0f))
    );

    EXPECT_FLOAT_EQ(distance, 2.0f);
}

TEST_F(CudaDeviceTest, AabbMissesWhenParallelToAnOutsideSlab) {
    const float distance = Testing::CudaTest::AabbRayDistance(
        UnitBox(),
        Raytracer::Ray(glm::vec3(2.0f, 0.0f, 3.0f), glm::vec3(0.0f, 0.0f, -1.0f))
    );

    EXPECT_FLOAT_EQ(distance, -1.0f);
}

TEST_F(CudaDeviceTest, AabbReturnsZeroWhenRayStartsInside) {
    const float distance = Testing::CudaTest::AabbRayDistance(
        UnitBox(),
        Raytracer::Ray(glm::vec3(0.0f), glm::vec3(1.0f, 0.0f, 0.0f))
    );

    EXPECT_FLOAT_EQ(distance, 0.0f);
}

TEST_F(CudaDeviceTest, AabbHandlesParallelAndNegativeDirectionRays) {
    const float parallelDistance = Testing::CudaTest::AabbRayDistance(
        UnitBox(),
        Raytracer::Ray(glm::vec3(-1.0f, 0.0f, 3.0f), glm::vec3(0.0f, 0.0f, -1.0f))
    );
    const float negativeDirectionDistance = Testing::CudaTest::AabbRayDistance(
        UnitBox(),
        Raytracer::Ray(glm::vec3(3.0f, 0.0f, 0.0f), glm::vec3(-1.0f, 0.0f, 0.0f))
    );

    EXPECT_FLOAT_EQ(parallelDistance, 2.0f);
    EXPECT_FLOAT_EQ(negativeDirectionDistance, 2.0f);
}

TEST_F(CudaDeviceTest, AabbAcceptsFaceEdgeAndCornerGrazes) {
    const float faceDistance = Testing::CudaTest::AabbRayDistance(
        UnitBox(),
        Raytracer::Ray(glm::vec3(-2.0f, 1.0f, 0.0f), glm::vec3(1.0f, 0.0f, 0.0f))
    );
    const float edgeDistance = Testing::CudaTest::AabbRayDistance(
        UnitBox(),
        Raytracer::Ray(glm::vec3(-2.0f, 1.0f, 1.0f), glm::vec3(1.0f, 0.0f, 0.0f))
    );
    const float cornerDistance = Testing::CudaTest::AabbRayDistance(
        UnitBox(),
        Raytracer::Ray(glm::vec3(-2.0f, 2.0f, 2.0f), glm::vec3(1.0f, -1.0f, -1.0f))
    );

    EXPECT_FLOAT_EQ(faceDistance, 1.0f);
    EXPECT_FLOAT_EQ(edgeDistance, 1.0f);
    EXPECT_NEAR(cornerDistance, std::sqrt(3.0f), 1.0e-6f);
}

TEST_F(CudaDeviceTest, TriangleHitHasPositiveDistanceAndValidBarycentrics) {
    Raytracer::BACoords barycentric{};
    const float distance = Testing::CudaTest::TriangleRayDistance(
        UnitTriangle(),
        Raytracer::Ray(glm::vec3(0.25f, 0.25f, 2.0f), glm::vec3(0.0f, 0.0f, -1.0f)),
        barycentric
    );

    EXPECT_FLOAT_EQ(distance, 2.0f);
    EXPECT_NEAR(barycentric.bA + barycentric.bB + barycentric.bC, 1.0f, 1.0e-6f);
    EXPECT_NEAR(barycentric.bA, 0.5f, 1.0e-6f);
    EXPECT_NEAR(barycentric.bB, 0.25f, 1.0e-6f);
    EXPECT_NEAR(barycentric.bC, 0.25f, 1.0e-6f);
}

TEST_F(CudaDeviceTest, TriangleCanBeHitFromEitherSide) {
    for (const Raytracer::Ray ray : {
             Raytracer::Ray(
                 glm::vec3(0.25f, 0.25f, 2.0f),
                 glm::vec3(0.0f, 0.0f, -1.0f)
             ),
             Raytracer::Ray(
                 glm::vec3(0.25f, 0.25f, -2.0f),
                 glm::vec3(0.0f, 0.0f, 1.0f)
             )}) {
        Raytracer::BACoords barycentric{};
        EXPECT_FLOAT_EQ(
            Testing::CudaTest::TriangleRayDistance(UnitTriangle(), ray, barycentric),
            2.0f
        );
    }
}

TEST_F(CudaDeviceTest, TriangleMissesOutsideAndForParallelOrCoplanarRays) {
    const Raytracer::Triangle triangle = UnitTriangle();
    Raytracer::BACoords barycentric{};

    EXPECT_LT(
        Testing::CudaTest::TriangleRayDistance(
            triangle,
            Raytracer::Ray(
                glm::vec3(2.0f, 2.0f, 1.0f),
                glm::vec3(0.0f, 0.0f, -1.0f)
            ),
            barycentric
        ),
        0.0f
    );
    EXPECT_LT(
        Testing::CudaTest::TriangleRayDistance(
            triangle,
            Raytracer::Ray(
                glm::vec3(0.25f, 0.25f, 1.0f),
                glm::vec3(1.0f, 0.0f, 0.0f)
            ),
            barycentric
        ),
        0.0f
    );
    EXPECT_LT(
        Testing::CudaTest::TriangleRayDistance(
            triangle,
            Raytracer::Ray(
                glm::vec3(0.25f, 0.25f, 0.0f),
                glm::vec3(1.0f, 0.0f, 0.0f)
            ),
            barycentric
        ),
        0.0f
    );
}

TEST_F(CudaDeviceTest, TriangleAcceptsEdgeAndVertexHits) {
    const Raytracer::Triangle triangle = UnitTriangle();
    Raytracer::BACoords barycentric{};

    EXPECT_FLOAT_EQ(
        Testing::CudaTest::TriangleRayDistance(
            triangle,
            Raytracer::Ray(
                glm::vec3(0.5f, 0.5f, 1.0f),
                glm::vec3(0.0f, 0.0f, -1.0f)
            ),
            barycentric
        ),
        1.0f
    );
    EXPECT_NEAR(barycentric.bB, 0.5f, 1.0e-6f);
    EXPECT_NEAR(barycentric.bC, 0.5f, 1.0e-6f);

    EXPECT_FLOAT_EQ(
        Testing::CudaTest::TriangleRayDistance(
            triangle,
            Raytracer::Ray(
                glm::vec3(0.0f, 0.0f, 1.0f),
                glm::vec3(0.0f, 0.0f, -1.0f)
            ),
            barycentric
        ),
        1.0f
    );
    EXPECT_NEAR(barycentric.bA, 1.0f, 1.0e-6f);
    EXPECT_NEAR(barycentric.bB, 0.0f, 1.0e-6f);
    EXPECT_NEAR(barycentric.bC, 0.0f, 1.0e-6f);
}

TEST_F(CudaDeviceTest, TriangleRejectsDegenerateAndAcceptsSkinnyGeometry) {
    Raytracer::Triangle degenerate = UnitTriangle();
    degenerate.p3 = glm::vec3(2.0f, 0.0f, 0.0f);
    Raytracer::BACoords barycentric{};
    EXPECT_LT(
        Testing::CudaTest::TriangleRayDistance(
            degenerate,
            Raytracer::Ray(
                glm::vec3(0.5f, 0.0f, 1.0f),
                glm::vec3(0.0f, 0.0f, -1.0f)
            ),
            barycentric
        ),
        0.0f
    );

    Raytracer::Triangle skinny = UnitTriangle();
    skinny.p3.y = 1.0e-4f;
    const float skinnyDistance = Testing::CudaTest::TriangleRayDistance(
        skinny,
        Raytracer::Ray(
            glm::vec3(0.25f, 2.5e-5f, 1.0f),
            glm::vec3(0.0f, 0.0f, -1.0f)
        ),
        barycentric
    );
    EXPECT_FLOAT_EQ(skinnyDistance, 1.0f);
    EXPECT_NEAR(barycentric.bA + barycentric.bB + barycentric.bC, 1.0f, 1.0e-5f);
}

TEST_F(CudaDeviceTest, BvhMatchesBruteForceForEmptyScene) {
    const BVH::BVH bvh({});
    const Raytracer::Ray ray(
        glm::vec3(0.0f, 0.0f, 2.0f),
        glm::vec3(0.0f, 0.0f, -1.0f)
    );

    EXPECT_TRUE(bvh.nodes.empty());
    EXPECT_TRUE(bvh.primitives.empty());
    ExpectEquivalentHits(
        Testing::CudaTest::TraceBvh(bvh, ray, Materials()),
        Testing::CudaTest::TraceBruteForce({}, ray)
    );
}

TEST_F(CudaDeviceTest, BvhMatchesBruteForceForOddAndEvenSceneSizes) {
    for (int shapeCount = 1; shapeCount <= 6; ++shapeCount) {
        std::vector<Raytracer::Hittable> shapes;
        std::vector<Raytracer::Ray> rays;
        shapes.reserve(shapeCount);
        rays.reserve(shapeCount + 1);

        for (int index = 0; index < shapeCount; ++index) {
            const glm::vec3 center(
                static_cast<float>(index * 3 - shapeCount),
                0.0f,
                -2.0f
            );
            shapes.push_back(MakeSphere(center, 0.75f, index % 4));
            rays.emplace_back(
                center + glm::vec3(0.0f, 0.0f, 3.0f),
                glm::vec3(0.0f, 0.0f, -1.0f)
            );
        }
        rays.emplace_back(glm::vec3(0.0f, 8.0f, 3.0f), glm::vec3(0.0f, 0.0f, -1.0f));

        CompareBvhAndBruteForce(shapes, rays);
    }
}

TEST_F(CudaDeviceTest, BvhMatchesBruteForceForOverlappingAndDegenerateBounds) {
    std::vector<Raytracer::Hittable> shapes{
        MakeSphere(glm::vec3(0.0f), 1.0f, 0),
        MakeSphere(glm::vec3(0.0f, 0.0f, -0.25f), 1.0f, 1),
        MakeSphere(glm::vec3(-3.0f, -2.0f, -1.0f), 0.75f, 2),
        MakeSphere(glm::vec3(5.0f, 0.0f, 0.0f), 0.5f, 3)
    };
    Raytracer::Triangle degenerate = UnitTriangle();
    degenerate.p1 = glm::vec3(10.0f, 0.0f, 0.0f);
    degenerate.p2 = glm::vec3(11.0f, 0.0f, 0.0f);
    degenerate.p3 = glm::vec3(12.0f, 0.0f, 0.0f);
    Raytracer::Hittable degenerateShape{degenerate};
    degenerateShape.materialIndex = 0;
    shapes.push_back(degenerateShape);

    CompareBvhAndBruteForce(
        shapes,
        {
            Raytracer::Ray(glm::vec3(0.0f, 0.0f, 5.0f), glm::vec3(0.0f, 0.0f, -1.0f)),
            Raytracer::Ray(glm::vec3(-3.0f, -2.0f, 4.0f), glm::vec3(0.0f, 0.0f, -1.0f)),
            Raytracer::Ray(glm::vec3(5.0f, 0.0f, 4.0f), glm::vec3(0.0f, 0.0f, -1.0f)),
            Raytracer::Ray(glm::vec3(30.0f), glm::vec3(1.0f, 0.0f, 0.0f))
        }
    );
}

TEST_F(CudaDeviceTest, BvhMatchesBruteForceForFixedSeedScenesAndRays) {
    std::mt19937 random(0x5EEDu);
    std::uniform_real_distribution<float> coordinate(-5.0f, 5.0f);
    std::uniform_real_distribution<float> radius(0.2f, 1.0f);

    std::vector<Raytracer::Hittable> shapes;
    for (std::uint16_t index = 0; index < 8; ++index) {
        shapes.push_back(
            MakeSphere(
                glm::vec3(coordinate(random), coordinate(random), coordinate(random)),
                radius(random),
                index % 4
            )
        );
    }

    std::vector<Raytracer::Ray> rays;
    for (int index = 0; index < 20; ++index) {
        const glm::vec3 origin(coordinate(random), coordinate(random), coordinate(random));
        glm::vec3 direction(coordinate(random), coordinate(random), coordinate(random));
        if (glm::length(direction) < 0.1f) {
            direction.z = 1.0f;
        }
        rays.emplace_back(origin, direction);
    }

    CompareBvhAndBruteForce(shapes, rays);
}

TEST_F(CudaDeviceTest, BvhReportsTriangleUvAndNormal) {
    const std::vector<Raytracer::Hittable> shapes{MakeTriangleHittable(2)};
    const BVH::BVH bvh(shapes);
    const Raytracer::Ray ray(
        glm::vec3(0.25f, 0.25f, 2.0f),
        glm::vec3(0.0f, 0.0f, -1.0f)
    );

    const Raytracer::HitRecord hit =
        Testing::CudaTest::TraceBvh(bvh, ray, Materials());

    EXPECT_FLOAT_EQ(hit.hitDistance, 2.0f);
    EXPECT_EQ(hit.matIndex, 2);
    EXPECT_NEAR(hit.uv.x, 0.25f, 1.0e-6f);
    EXPECT_NEAR(hit.uv.y, 0.25f, 1.0e-6f);
    EXPECT_NEAR(hit.normal.x, 0.0f, 1.0e-6f);
    EXPECT_NEAR(hit.normal.y, 0.0f, 1.0e-6f);
    EXPECT_NEAR(hit.normal.z, 1.0f, 1.0e-6f);
}
