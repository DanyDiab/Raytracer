#include "../headers/Camera/PBRRender.cuh"

__device__ glm::vec3 PBRShade(
    const Raytracer::Ray& inRay,
    curandState_t* prngState,
    BVH::BVHNode* nodes,
    Raytracer::Hittable* primitives,
    Raytracer::Material* materialTable,
    cudaTextureObject_t* textures,
    glm::vec3 skyColor,
    int maxBounces
) {
    Raytracer::Ray ray = inRay;

    Raytracer::HitRecord hi = BVH::trace(ray, nodes, primitives, materialTable);
    if (hi.hitDistance < 0.0f) {
        return skyColor;
    }

    Raytracer::Material matHit = materialTable[hi.matIndex];

    int numBounced = 1;

    glm::vec3 throughput = matHit.albedo;
    glm::vec3 incomingLight = glm::vec3(0);
    glm::vec3 outputtedLight = matHit.emittedColor;

    if (matHit.baseColorTextureIndex != -1) {
        cudaTextureObject_t tex = textures[matHit.baseColorTextureIndex];
        float4 texColor = tex2D<float4>(tex, hi.uv.x, hi.uv.y);
        throughput *= glm::vec3(texColor.x, texColor.y, texColor.z);
    }

    while (numBounced < maxBounces) {

        glm::vec3 hitPoint = (ray.dir * hi.hitDistance) + ray.origin;

        ray.dir = ray.determineScatterDirection(materialTable[hi.matIndex], hi.normal, prngState);
        ray.origin = hitPoint + (ray.dir * .001f);

        hi = BVH::trace(ray, nodes, primitives, materialTable);
        if (hi.hitDistance < 0.001f) {
            incomingLight += skyColor * throughput;
            break;
        }

        matHit = materialTable[hi.matIndex];
        outputtedLight += matHit.emittedColor;
        incomingLight += outputtedLight * throughput;

        glm::vec3 throughputToAdd = matHit.albedo;
        if (matHit.baseColorTextureIndex != -1) {
            cudaTextureObject_t tex = textures[matHit.baseColorTextureIndex];
            float4 texColor = tex2D<float4>(tex, hi.uv.x, hi.uv.y);
            throughputToAdd *= glm::vec3(texColor.x, texColor.y, texColor.z);
        }
        throughput *= throughputToAdd;
        numBounced++;
    }

    return incomingLight;
}
