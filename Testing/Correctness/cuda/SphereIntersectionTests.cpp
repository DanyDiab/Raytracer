#include "CudaTestHelper.cuh"

#include <gtest/gtest.h>

namespace {

class CudaSphereTest : public ::testing::Test {
protected:
    void SetUp() override {
        if (!Testing::CudaTest::DeviceAvailable()) {
            GTEST_SKIP() << "CUDA correctness test requires a CUDA runtime device";
        }
    }
};

Raytracer::Sphere UnitSphereAtOrigin() {
    return Raytracer::Sphere{1.0f, glm::vec3(0.0f)};
}

} // namespace

TEST_F(CudaSphereTest, OutsideHitReturnsNearestEntryDistance) {
    const float distance = Testing::CudaTest::SphereRayDistance(
        UnitSphereAtOrigin(),
        Raytracer::Ray(glm::vec3(0.0f, 0.0f, 5.0f), glm::vec3(0.0f, 0.0f, -1.0f))
    );

    EXPECT_FLOAT_EQ(distance, 4.0f);
}

TEST_F(CudaSphereTest, InsideHitReturnsExitDistance) {
    const float distance = Testing::CudaTest::SphereRayDistance(
        UnitSphereAtOrigin(),
        Raytracer::Ray(glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, -1.0f))
    );

    EXPECT_FLOAT_EQ(distance, 1.0f);
}

TEST_F(CudaSphereTest, TangentRayHitsAtSinglePoint) {
    const float distance = Testing::CudaTest::SphereRayDistance(
        UnitSphereAtOrigin(),
        Raytracer::Ray(glm::vec3(1.0f, 0.0f, 5.0f), glm::vec3(0.0f, 0.0f, -1.0f))
    );

    EXPECT_FLOAT_EQ(distance, 5.0f);
}

TEST_F(CudaSphereTest, RayPassingBesideSphereMisses) {
    const float distance = Testing::CudaTest::SphereRayDistance(
        UnitSphereAtOrigin(),
        Raytracer::Ray(glm::vec3(1.5f, 0.0f, 5.0f), glm::vec3(0.0f, 0.0f, -1.0f))
    );

    EXPECT_FLOAT_EQ(distance, -1.0f);
}

TEST_F(CudaSphereTest, RayDirectedAwayFromSphereMisses) {
    const float distance = Testing::CudaTest::SphereRayDistance(
        UnitSphereAtOrigin(),
        Raytracer::Ray(glm::vec3(0.0f, 0.0f, 5.0f), glm::vec3(0.0f, 0.0f, 1.0f))
    );

    EXPECT_FLOAT_EQ(distance, -1.0f);
}

TEST_F(CudaSphereTest, DirectionLengthDoesNotChangeHitDistance) {
    const float distance = Testing::CudaTest::SphereRayDistance(
        UnitSphereAtOrigin(),
        Raytracer::Ray(glm::vec3(0.0f, 0.0f, 5.0f), glm::vec3(0.0f, 0.0f, -2.0f))
    );

    EXPECT_FLOAT_EQ(distance, 4.0f);
}

TEST_F(CudaSphereTest, TranslatedSphereUsesItsCenter) {
    const float distance = Testing::CudaTest::SphereRayDistance(
        Raytracer::Sphere{1.0f, glm::vec3(3.0f, -2.0f, 1.0f)},
        Raytracer::Ray(glm::vec3(3.0f, -2.0f, 6.0f), glm::vec3(0.0f, 0.0f, -1.0f))
    );

    EXPECT_FLOAT_EQ(distance, 4.0f);
}
