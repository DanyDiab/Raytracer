#include "PerformanceScene.hpp"

#include "Camera/Camera.hpp"
#include "Hittables/BVH.cuh"
#include "Util/PRNG.cuh"

#include <cuda_runtime.h>

#include <chrono>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace Performance {

namespace {

void checkCuda(cudaError_t status, const std::string& operation) {
    if (status != cudaSuccess) {
        throw std::runtime_error(operation + ": " + cudaGetErrorString(status));
    }
}

template <typename Type>
class DeviceBuffer {
public:
    explicit DeviceBuffer(std::size_t count) {
        if (count != 0) {
            checkCuda(cudaMalloc(reinterpret_cast<void**>(&data), count * sizeof(Type)), "cudaMalloc");
        }
    }

    ~DeviceBuffer() {
        if (data != nullptr) {
            cudaFree(data);
        }
    }

    DeviceBuffer(const DeviceBuffer&) = delete;
    DeviceBuffer& operator=(const DeviceBuffer&) = delete;

    Type* get() const { return data; }

private:
    Type* data = nullptr;
};

struct TraversalTotals {
    std::uint64_t aabbTests = 0;
    std::uint64_t primitiveTests = 0;
    std::uint64_t primitiveHits = 0;
    std::uint64_t tracedRays = 0;
    double setupMilliseconds = 0.0;
    double kernelMilliseconds = 0.0;
};

__global__ void countScenePaths(
    int numPixels,
    int samplesPerPixel,
    int maxBounces,
    CameraRayGenerationInfo cameraInfo,
    BVH::BVHNode* nodes,
    Raytracer::Hittable* primitives,
    Raytracer::Material* materials,
    curandState_t* randomStates,
    std::uint64_t* aabbTotals,
    std::uint64_t* primitiveTotals,
    std::uint64_t* hitTotals,
    std::uint64_t* rayTotals
) {
    const int pixelIndex = threadIdx.x + blockDim.x * blockIdx.x;
    if (pixelIndex >= numPixels) {
        return;
    }

    curandState_t randomState = randomStates[pixelIndex];
    std::uint64_t aabbCount = 0;
    std::uint64_t primitiveCount = 0;
    std::uint64_t hitCount = 0;
    std::uint64_t rayCount = 0;

    for (int sample = 0; sample < samplesPerPixel; ++sample) {
        Raytracer::Ray ray = Raytracer::generateRayWithDeviation(
            cameraInfo,
            0.0,
            pixelIndex,
            &randomState
        );

        int localAabbCount = 0;
        int localPrimitiveCount = 0;
        BVH::BVHIntersectCount counter{
            .AABBIntersectCount = &localAabbCount,
            .primIntersectCount = &localPrimitiveCount
        };
        Raytracer::HitRecord hit = BVH::trace(ray, nodes, primitives, materials, &counter);
        aabbCount += static_cast<std::uint64_t>(localAabbCount);
        primitiveCount += static_cast<std::uint64_t>(localPrimitiveCount);
        ++rayCount;
        if (hit.hitDistance < 0.0f) {
            continue;
        }
        ++hitCount;

        int numBounced = 1;
        while (numBounced < maxBounces) {
            ray.redirect(
                materials[hit.matIndex],
                hit.normal,
                hit.hitDistance,
                &randomState
            );

            localAabbCount = 0;
            localPrimitiveCount = 0;
            hit = BVH::trace(ray, nodes, primitives, materials, &counter);
            aabbCount += static_cast<std::uint64_t>(localAabbCount);
            primitiveCount += static_cast<std::uint64_t>(localPrimitiveCount);
            ++rayCount;
            if (hit.hitDistance >= 0.0f) {
                ++hitCount;
            }
            if (hit.hitDistance < 0.001f) {
                break;
            }
            ++numBounced;
        }
    }

    randomStates[pixelIndex] = randomState;
    aabbTotals[pixelIndex] = aabbCount;
    primitiveTotals[pixelIndex] = primitiveCount;
    hitTotals[pixelIndex] = hitCount;
    rayTotals[pixelIndex] = rayCount;
}

TraversalTotals countTraversals(
    const PerformanceConfig& config,
    const PerformanceScene& scene,
    const BVH::BVH& bvh
) {
    int deviceCount = 0;
    checkCuda(cudaGetDeviceCount(&deviceCount), "Could not query CUDA devices");
    if (deviceCount == 0) {
        throw std::runtime_error("Performance profiling requires a CUDA device");
    }
    if (bvh.nodes.empty() || bvh.primitives.empty() || scene.scene.primitives.materialTable.empty()) {
        throw std::runtime_error("Cannot profile a scene without BVH nodes, primitives, and materials");
    }

    const int numPixels = config.width * config.height;
    const auto setupStart = std::chrono::steady_clock::now();
    DeviceBuffer<BVH::BVHNode> deviceNodes(bvh.nodes.size());
    DeviceBuffer<Raytracer::Hittable> devicePrimitives(bvh.primitives.size());
    DeviceBuffer<Raytracer::Material> deviceMaterials(scene.scene.primitives.materialTable.size());
    DeviceBuffer<curandState_t> randomStates(static_cast<std::size_t>(numPixels));
    DeviceBuffer<std::uint64_t> deviceAabbTotals(static_cast<std::size_t>(numPixels));
    DeviceBuffer<std::uint64_t> devicePrimitiveTotals(static_cast<std::size_t>(numPixels));
    DeviceBuffer<std::uint64_t> deviceHitTotals(static_cast<std::size_t>(numPixels));
    DeviceBuffer<std::uint64_t> deviceRayTotals(static_cast<std::size_t>(numPixels));

    checkCuda(cudaMemcpy(
        deviceNodes.get(), bvh.nodes.data(), bvh.nodes.size() * sizeof(BVH::BVHNode), cudaMemcpyHostToDevice
    ), "Copy BVH nodes");
    checkCuda(cudaMemcpy(
        devicePrimitives.get(), bvh.primitives.data(),
        bvh.primitives.size() * sizeof(Raytracer::Hittable), cudaMemcpyHostToDevice
    ), "Copy BVH primitives");
    checkCuda(cudaMemcpy(
        deviceMaterials.get(), scene.scene.primitives.materialTable.data(),
        scene.scene.primitives.materialTable.size() * sizeof(Raytracer::Material), cudaMemcpyHostToDevice
    ), "Copy scene materials");

    constexpr int threads = 256;
    const int blocks = (numPixels + threads - 1) / threads;
    PRNG::initRandStates<<<blocks, threads>>>(config.seed, randomStates.get(), numPixels);
    checkCuda(cudaGetLastError(), "Initialize traversal random states");
    checkCuda(cudaDeviceSynchronize(), "Synchronize traversal random-state setup");
    const auto setupEnd = std::chrono::steady_clock::now();

    cudaEvent_t startEvent = nullptr;
    cudaEvent_t endEvent = nullptr;
    checkCuda(cudaEventCreate(&startEvent), "Create traversal start event");
    try {
        checkCuda(cudaEventCreate(&endEvent), "Create traversal end event");
        const CameraRayGenerationInfo cameraInfo = scene.scene.camera.GetRayGenerationInfo();
        checkCuda(cudaEventRecord(startEvent), "Record traversal start event");
        countScenePaths<<<blocks, threads>>>(
            numPixels,
            config.samplesPerPixel,
            config.maxBounces,
            cameraInfo,
            deviceNodes.get(),
            devicePrimitives.get(),
            deviceMaterials.get(),
            randomStates.get(),
            deviceAabbTotals.get(),
            devicePrimitiveTotals.get(),
            deviceHitTotals.get(),
            deviceRayTotals.get()
        );
        checkCuda(cudaGetLastError(), "Launch traversal counter pass");
        checkCuda(cudaEventRecord(endEvent), "Record traversal end event");
        checkCuda(cudaEventSynchronize(endEvent), "Synchronize traversal counter pass");

        TraversalTotals totals;
        float kernelMilliseconds = 0.0f;
        checkCuda(cudaEventElapsedTime(
            &kernelMilliseconds, startEvent, endEvent
        ), "Measure traversal counter pass");
        totals.kernelMilliseconds = kernelMilliseconds;
        totals.setupMilliseconds = std::chrono::duration<double, std::milli>(
            setupEnd - setupStart
        ).count();

        std::vector<std::uint64_t> aabbCounts(static_cast<std::size_t>(numPixels));
        std::vector<std::uint64_t> primitiveCounts(static_cast<std::size_t>(numPixels));
        std::vector<std::uint64_t> hitCounts(static_cast<std::size_t>(numPixels));
        std::vector<std::uint64_t> rayCounts(static_cast<std::size_t>(numPixels));
        checkCuda(cudaMemcpy(
            aabbCounts.data(), deviceAabbTotals.get(), aabbCounts.size() * sizeof(std::uint64_t), cudaMemcpyDeviceToHost
        ), "Read AABB traversal counts");
        checkCuda(cudaMemcpy(
            primitiveCounts.data(), devicePrimitiveTotals.get(),
            primitiveCounts.size() * sizeof(std::uint64_t), cudaMemcpyDeviceToHost
        ), "Read primitive traversal counts");
        checkCuda(cudaMemcpy(
            hitCounts.data(), deviceHitTotals.get(), hitCounts.size() * sizeof(std::uint64_t), cudaMemcpyDeviceToHost
        ), "Read primitive hit counts");
        checkCuda(cudaMemcpy(
            rayCounts.data(), deviceRayTotals.get(), rayCounts.size() * sizeof(std::uint64_t), cudaMemcpyDeviceToHost
        ), "Read traced path-ray counts");
        for (std::size_t index = 0; index < aabbCounts.size(); ++index) {
            totals.aabbTests += aabbCounts[index];
            totals.primitiveTests += primitiveCounts[index];
            totals.primitiveHits += hitCounts[index];
            totals.tracedRays += rayCounts[index];
        }

        cudaEventDestroy(startEvent);
        cudaEventDestroy(endEvent);
        return totals;
    } catch (...) {
        if (startEvent != nullptr) cudaEventDestroy(startEvent);
        if (endEvent != nullptr) cudaEventDestroy(endEvent);
        throw;
    }
}

const char* projectionName(ProjectionType projection) {
    return projection == ORTHOGRAPHIC ? "orthographic" : "perspective";
}

} // namespace

TestResult profileScene(const PerformanceConfig& config, const PerformanceSceneLoader& loader) {
    if (!loader) {
        throw std::runtime_error("Performance scene has no loader");
    }
    PerformanceScene scene = loader(config);
    if (scene.primitiveCount != scene.scene.primitives.shapeList.size()) {
        throw std::runtime_error("Performance scene primitive metadata does not match its geometry");
    }

    const auto bvhStart = std::chrono::steady_clock::now();
    BVH::BVH bvh(scene.scene.primitives.shapeList);
    const auto bvhEnd = std::chrono::steady_clock::now();
    const double bvhBuildMilliseconds = std::chrono::duration<double, std::milli>(
        bvhEnd - bvhStart
    ).count();

    const TraversalTotals traversal = countTraversals(config, scene, bvh);
    const auto renderStart = std::chrono::steady_clock::now();
    const std::vector<glm::vec3> pixels = scene.scene.camera.Render(
        scene.scene,
        0,
        config.seed
    );
    const auto renderEnd = std::chrono::steady_clock::now();
    const std::size_t expectedPixelCount =
        static_cast<std::size_t>(config.width) * static_cast<std::size_t>(config.height);
    if (pixels.size() != expectedPixelCount) {
        throw std::runtime_error("Scene render returned an unexpected pixel count: " + scene.name);
    }

    const std::uint64_t cameraPathSamples = expectedPixelCount
        * static_cast<std::uint64_t>(config.samplesPerPixel);
    const double tracedRays = static_cast<double>(traversal.tracedRays);
    const double pathSamples = static_cast<double>(cameraPathSamples);
    const double tracedRayDenominator = tracedRays > 0.0 ? tracedRays : 1.0;

    return TestResult{
        .parameters = {
            {"scene", scene.name, ""},
            {"projection_type", projectionName(config.projection), ""},
            {"primitive_count", scene.primitiveCount, "shapes"},
            {"width", config.width, "pixels"},
            {"height", config.height, "pixels"},
            {"samples_per_pixel", config.samplesPerPixel, "samples/pixel"},
            {"max_bounces", config.maxBounces, "bounces"},
            {"seed", config.seed, ""}
        },
        .metrics = {
            {"bvh_build_wall_ms", bvhBuildMilliseconds, "ms"},
            {"bvh_node_count", bvh.nodes.size(), "nodes"},
            {"bvh_primitive_count", bvh.primitives.size(), "shapes"},
            {"counter_pass_gpu_setup_wall_ms", traversal.setupMilliseconds, "ms"},
            {"counter_pass_kernel_ms", traversal.kernelMilliseconds, "ms"},
            {"camera_path_samples", cameraPathSamples, "samples"},
            {"traced_path_rays", traversal.tracedRays, "rays"},
            {"aabb_tests_total", traversal.aabbTests, "tests"},
            {"primitive_tests_total", traversal.primitiveTests, "tests"},
            {"primitive_hits_total", traversal.primitiveHits, "hits"},
            {"aabb_tests_per_camera_sample", traversal.aabbTests / pathSamples, "tests/sample"},
            {"primitive_tests_per_camera_sample", traversal.primitiveTests / pathSamples, "tests/sample"},
            {"aabb_tests_per_traced_ray", traversal.aabbTests / tracedRayDenominator, "tests/ray"},
            {"primitive_tests_per_traced_ray", traversal.primitiveTests / tracedRayDenominator, "tests/ray"},
            {"primitive_hits_per_traced_ray", traversal.primitiveHits / tracedRayDenominator, "hits/ray"},
            {"camera_render_end_to_end_wall_ms", std::chrono::duration<double, std::milli>(
                renderEnd - renderStart
            ).count(), "ms"}
        }
    };
}

} // namespace Performance
