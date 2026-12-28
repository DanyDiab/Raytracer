#include "../../headers/Camera/RenderModes/DebugNormalsRender.cuh"

__device__ glm::vec3 DebugNormalsShade(
    const Raytracer::Ray& ray,
    BVH::BVHNode* nodes,
    Raytracer::Hittable* primitives,
    Raytracer::Material* materialTable,
    glm::vec3 skyColor
) {
    Raytracer::HitRecord hi = BVH::trace(ray, nodes, primitives, materialTable);
    if (hi.hitDistance < 0.0f) {
        return skyColor;
    }
    return hi.normal * 0.5f + 0.5f;
}
