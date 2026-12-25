#include "SponzaRenderTest.hpp"

#include "Camera/Camera.hpp"
#include "Camera/RenderFlags.hpp"
#include "Readers/ModelReader.hpp"
#include "Scenes/SceneInfo.hpp"

#include <cuda_runtime.h>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#ifndef RAYTRACER_MODEL_DIR
#define RAYTRACER_MODEL_DIR "Models"
#endif

namespace Performance::TestInstances {

namespace {

constexpr int kWidth = 960;
constexpr int kHeight = 540;
constexpr int kSamplesPerPixel = 10;
constexpr int kMaxBounces = 16;
constexpr float kFieldOfView = 65.0f;
constexpr unsigned long long kSeed = 20250308ULL;

struct ModelBounds {
    glm::vec3 min;
    glm::vec3 max;
    bool hasGeometry = false;
};

struct SponzaSceneSetup {
    Scenes::SceneInfo scene;
    glm::vec3 cameraPosition;
    glm::vec3 lookTarget;
};

ModelBounds getTriangleBounds(const Scenes::ScenePrimitives& primitives) {
    const float infinity = std::numeric_limits<float>::infinity();
    ModelBounds bounds{glm::vec3(infinity), glm::vec3(-infinity), false};

    for (const Raytracer::Hittable& hittable : primitives.shapeList) {
        if (hittable.shapeType != Raytracer::SHAPE_TRIANGLE) {
            continue;
        }

        const Raytracer::Triangle& triangle = hittable.shape.triangle;
        bounds.min = glm::min(bounds.min, triangle.p1);
        bounds.min = glm::min(bounds.min, triangle.p2);
        bounds.min = glm::min(bounds.min, triangle.p3);
        bounds.max = glm::max(bounds.max, triangle.p1);
        bounds.max = glm::max(bounds.max, triangle.p2);
        bounds.max = glm::max(bounds.max, triangle.p3);
        bounds.hasGeometry = true;
    }
    return bounds;
}

SponzaSceneSetup makeSponzaScene(Scenes::ScenePrimitives primitives) {
    const ModelBounds bounds = getTriangleBounds(primitives);
    if (!bounds.hasGeometry) {
        throw std::runtime_error("Sponza GLB contains no triangle geometry");
    }

    const glm::vec3 extent = bounds.max - bounds.min;
    const glm::vec3 center = (bounds.min + bounds.max) * 0.5f;
    const bool lookAlongX = extent.x > extent.z;
    const float axisExtent = lookAlongX ? extent.x : extent.z;
    if (!(axisExtent > 0.0f) || !(extent.y > 0.0f)) {
        throw std::runtime_error("Sponza GLB has degenerate bounds");
    }

    glm::vec3 cameraPosition = center;
    glm::vec3 lookTarget = center;
    if (lookAlongX) {
        cameraPosition.x -= axisExtent * 0.18f;
        lookTarget.x += axisExtent * 0.18f;
    } else {
        cameraPosition.z -= axisExtent * 0.18f;
        lookTarget.z += axisExtent * 0.18f;
    }
    cameraPosition.y = bounds.min.y + extent.y * 0.12f;
    lookTarget.y = bounds.min.y + extent.y * 0.32f;

    const glm::vec3 direction = lookTarget - cameraPosition;
    const float horizontalLength = std::sqrt(
        direction.x * direction.x + direction.z * direction.z
    );
    const float pitch = std::atan2(-direction.y, horizontalLength);
    const float yaw = std::atan2(direction.x, direction.z);

    const ViewportInfo viewport{
        .near = 0.001f,
        .far = 20000.0f,
        .width = kWidth,
        .height = kHeight
    };
    CamInfo cameraInfo{};
    cameraInfo.projection = {
        .projType = PERSPECTIVE,
        .fov = kFieldOfView
    };
    cameraInfo.quality = {
        .SamplesPerPixel = kSamplesPerPixel,
        .maxNumBounces = kMaxBounces
    };

    Camera camera(
        viewport,
        cameraInfo,
        cameraPosition,
        glm::quat(glm::vec3(pitch, yaw, 0.0f))
    );
    return SponzaSceneSetup{
        .scene = Scenes::SceneInfo{
            .primitives = std::move(primitives),
            .viewport = viewport,
            .camera = camera
        },
        .cameraPosition = cameraPosition,
        .lookTarget = lookTarget
    };
}

} // namespace

TestResult sponza10SppRender() {
    int deviceCount = 0;
    const cudaError_t cudaStatus = cudaGetDeviceCount(&deviceCount);
    if (cudaStatus != cudaSuccess) {
        throw std::runtime_error(
            "Could not query CUDA devices: " + std::string(cudaGetErrorString(cudaStatus))
        );
    }
    if (deviceCount == 0) {
        throw std::runtime_error("Sponza render benchmark requires a CUDA device");
    }

    const std::filesystem::path modelPath =
        std::filesystem::path(RAYTRACER_MODEL_DIR) / "sponza.glb";
    if (!std::filesystem::is_regular_file(modelPath)) {
        throw std::runtime_error("Sponza model not found: " + modelPath.string());
    }

    Scenes::ScenePrimitives primitives = FileOps::ModelReader::ReadModel(modelPath.string());
    const std::size_t primitiveCount = primitives.shapeList.size();
    SponzaSceneSetup setup = makeSponzaScene(std::move(primitives));

    const auto start = std::chrono::steady_clock::now();
    const std::vector<glm::vec3> pixels = setup.scene.camera.Render(
        setup.scene,
        Flags::bitFor("-pro"),
        kSeed
    );
    const auto end = std::chrono::steady_clock::now();

    if (pixels.size() != static_cast<std::size_t>(kWidth * kHeight)) {
        throw std::runtime_error("Sponza render returned an unexpected pixel count");
    }

    const double renderMilliseconds = std::chrono::duration<double, std::milli>(end - start).count();
    return TestResult{
        .parameters = {
            {"scene", "Sponza", ""},
            {"model_path", "Models/sponza.glb", ""},
            {"projection", "perspective", ""},
            {"width", kWidth, "pixels"},
            {"height", kHeight, "pixels"},
            {"samples_per_pixel", kSamplesPerPixel, "samples/pixel"},
            {"max_bounces", kMaxBounces, "bounces"},
            {"field_of_view", kFieldOfView, "degrees"},
            {"camera_position_x", setup.cameraPosition.x, "world_units"},
            {"camera_position_y", setup.cameraPosition.y, "world_units"},
            {"camera_position_z", setup.cameraPosition.z, "world_units"},
            {"camera_target_x", setup.lookTarget.x, "world_units"},
            {"camera_target_y", setup.lookTarget.y, "world_units"},
            {"camera_target_z", setup.lookTarget.z, "world_units"},
            {"seed", kSeed, ""},
            {"primitive_count", primitiveCount, "shapes"}
        },
        .metrics = {
            {"render_call_wall_ms", renderMilliseconds, "ms"}
        }
    };
}

} // namespace Performance::TestInstances
