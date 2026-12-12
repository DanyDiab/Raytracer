#include "CudaTestHelper.cuh"

#include "Ray.cuh"
#include "UVSampler.cuh"

#include <cuda_runtime.h>

#include <stdexcept>
#include <string>

namespace {

void checkCuda(cudaError_t result, const char* operation) {
    if (result != cudaSuccess) {
        throw std::runtime_error(
            std::string(operation) + ": " + cudaGetErrorString(result)
        );
    }
}

template <typename T>
class DeviceBuffer {
public:
    explicit DeviceBuffer(std::size_t count) {
        if (count > 0) {
            checkCuda(cudaMalloc(&data_, count * sizeof(T)), "cudaMalloc");
        }
    }

    ~DeviceBuffer() {
        if (data_ != nullptr) {
            cudaFree(data_);
        }
    }

    DeviceBuffer(const DeviceBuffer&) = delete;
    DeviceBuffer& operator=(const DeviceBuffer&) = delete;

    T* get() const {
        return data_;
    }

    void copyFromHost(const T* source, std::size_t count) {
        if (count > 0) {
            checkCuda(
                cudaMemcpy(data_, source, count * sizeof(T), cudaMemcpyHostToDevice),
                "cudaMemcpy host-to-device"
            );
        }
    }

    void copyToHost(T* destination, std::size_t count) const {
        if (count > 0) {
            checkCuda(
                cudaMemcpy(destination, data_, count * sizeof(T), cudaMemcpyDeviceToHost),
                "cudaMemcpy device-to-host"
            );
        }
    }

private:
    T* data_{};
};

void finishKernel() {
    checkCuda(cudaGetLastError(), "CUDA test kernel launch");
    checkCuda(cudaDeviceSynchronize(), "CUDA test kernel synchronization");
}

__global__ void AabbRayKernel(BVH::AABB aabb, Raytracer::Ray ray, float* distance) {
    *distance = aabb.RayCollide(ray);
}

__global__ void TriangleRayKernel(
    Raytracer::Triangle triangle,
    Raytracer::Ray ray,
    float* distance,
    Raytracer::BACoords* barycentric
) {
    *distance = TriangleRayCollide(triangle, ray, *barycentric);
}

__global__ void SphereRayKernel(
    Raytracer::Sphere sphere,
    Raytracer::Ray ray,
    float* distance
) {
    *distance = SphereRayCollide(sphere, ray);
}

__global__ void BvhTraceKernel(
    Raytracer::Ray ray,
    const BVH::BVHNode* nodes,
    const Raytracer::Hittable* primitives,
    const Raytracer::Material* materials,
    Raytracer::HitRecord* result
) {
    *result = BVH::trace(ray, nodes, primitives, materials);
}

__global__ void CameraRayKernel(
    CameraRayGenerationInfo camInfo,
    int index,
    Raytracer::Ray* result
) {
    curandState_t state;
    curand_init(0, static_cast<unsigned long long>(index), 0, &state);
    *result = Raytracer::generateRayWithDeviation(camInfo, 0.0, index, &state);
}

__global__ void BruteForceTraceKernel(
    Raytracer::Ray ray,
    const Raytracer::Hittable* primitives,
    int primitiveCount,
    Raytracer::HitRecord* result
) {
    Raytracer::HitRecord closest{};
    closest.hitDistance = -1.0f;
    closest.matIndex = -1;
    int closestPrimitiveIndex = -1;

    for (int index = 0; index < primitiveCount; ++index) {
        const Raytracer::HitRecord hit = primitives[index].rayCollide(ray);
        if (hit.hitDistance < 0.0f) {
            continue;
        }

        if (closestPrimitiveIndex < 0 || hit.hitDistance < closest.hitDistance) {
            closest = hit;
            closest.matIndex = primitives[index].materialIndex;
            closestPrimitiveIndex = index;
        }
    }

    if (closestPrimitiveIndex >= 0) {
        const Raytracer::Hittable& primitive = primitives[closestPrimitiveIndex];
        if (closest.hasBarycentrics) {
            const Raytracer::Triangle& triangle = primitive.shape.triangle;
            closest.uv = sampleUV(
                closest.barycentric,
                triangle.uv1,
                triangle.uv2,
                triangle.uv3
            );
        }
        closest.normal = primitive.getShapeNormal(
            closest.hitDistance,
            ray,
            closest.barycentric
        );
    }

    *result = closest;
}

} // namespace

namespace Testing::CudaTest {

bool DeviceAvailable() noexcept {
    int deviceCount = 0;
    const cudaError_t result = cudaGetDeviceCount(&deviceCount);
    if (result != cudaSuccess) {
        cudaGetLastError();
        return false;
    }
    return deviceCount > 0;
}

float AabbRayDistance(const BVH::AABB& aabb, const Raytracer::Ray& ray) {
    DeviceBuffer<float> deviceDistance(1);
    AabbRayKernel<<<1, 1>>>(aabb, ray, deviceDistance.get());
    finishKernel();

    float distance = 0.0f;
    deviceDistance.copyToHost(&distance, 1);
    return distance;
}

float TriangleRayDistance(
    const Raytracer::Triangle& triangle,
    const Raytracer::Ray& ray,
    Raytracer::BACoords& barycentric
) {
    DeviceBuffer<float> deviceDistance(1);
    DeviceBuffer<Raytracer::BACoords> deviceBarycentric(1);
    TriangleRayKernel<<<1, 1>>>(
        triangle,
        ray,
        deviceDistance.get(),
        deviceBarycentric.get()
    );
    finishKernel();

    float distance = 0.0f;
    deviceDistance.copyToHost(&distance, 1);
    deviceBarycentric.copyToHost(&barycentric, 1);
    return distance;
}

float SphereRayDistance(const Raytracer::Sphere& sphere, const Raytracer::Ray& ray) {
    DeviceBuffer<float> deviceDistance(1);
    SphereRayKernel<<<1, 1>>>(sphere, ray, deviceDistance.get());
    finishKernel();

    float distance = 0.0f;
    deviceDistance.copyToHost(&distance, 1);
    return distance;
}

Raytracer::HitRecord TraceBvh(
    const BVH::BVH& bvh,
    const Raytracer::Ray& ray,
    const std::vector<Raytracer::Material>& materials
) {
    DeviceBuffer<BVH::BVHNode> deviceNodes(bvh.nodes.size());
    deviceNodes.copyFromHost(bvh.nodes.data(), bvh.nodes.size());
    DeviceBuffer<Raytracer::Hittable> devicePrimitives(bvh.primitives.size());
    devicePrimitives.copyFromHost(bvh.primitives.data(), bvh.primitives.size());
    DeviceBuffer<Raytracer::Material> deviceMaterials(materials.size());
    deviceMaterials.copyFromHost(materials.data(), materials.size());
    DeviceBuffer<Raytracer::HitRecord> deviceResult(1);

    BvhTraceKernel<<<1, 1>>>(
        ray,
        deviceNodes.get(),
        devicePrimitives.get(),
        deviceMaterials.get(),
        deviceResult.get()
    );
    finishKernel();

    Raytracer::HitRecord result{};
    deviceResult.copyToHost(&result, 1);
    return result;
}

Raytracer::Ray CameraRayForPixel(const CameraRayGenerationInfo& camInfo, int index) {
    DeviceBuffer<Raytracer::Ray> deviceResult(1);
    CameraRayKernel<<<1, 1>>>(camInfo, index, deviceResult.get());
    finishKernel();

    Raytracer::Ray result{};
    deviceResult.copyToHost(&result, 1);
    return result;
}

Raytracer::HitRecord TraceBruteForce(
    const std::vector<Raytracer::Hittable>& primitives,
    const Raytracer::Ray& ray
) {
    if (primitives.empty()) {
        Raytracer::HitRecord miss{};
        miss.hitDistance = -1.0f;
        miss.matIndex = -1;
        return miss;
    }

    DeviceBuffer<Raytracer::Hittable> devicePrimitives(primitives.size());
    devicePrimitives.copyFromHost(primitives.data(), primitives.size());
    DeviceBuffer<Raytracer::HitRecord> deviceResult(1);

    BruteForceTraceKernel<<<1, 1>>>(
        ray,
        devicePrimitives.get(),
        static_cast<int>(primitives.size()),
        deviceResult.get()
    );
    finishKernel();

    Raytracer::HitRecord result{};
    deviceResult.copyToHost(&result, 1);
    return result;
}

} // namespace Testing::CudaTest
