#include "../../headers/Camera/RenderModes/DebugHeatmap.cuh"
#include "../../headers/Hittables/BVH.cuh"

__device__ glm::vec3 countsToColor(BVH::BVHIntersectCount& count){
    float k = 100000.0f;

    int tot = *count.AABBIntersectCount + *count.primIntersectCount;
    return glm::vec3(tot / k);
}


__device__ glm::vec3 DebugHeatMapShade(
    Raytracer::Ray& ray,
    curandState_t* prngState,
    BVH::BVHNode* nodes,
    Raytracer::Hittable* primitives,
    Raytracer::Material* materialTable,
    int maxBounces
){
    int aabbCount = 0;
    int primCount = 0;

    BVH::BVHIntersectCount count{&aabbCount, &primCount};

    Raytracer::HitRecord hr = BVH::trace(ray, nodes, primitives, materialTable, &count);

    if(hr.hitDistance < 0.0f){
        return countsToColor(count);
    }

    ray.redirect(
        materialTable[hr.matIndex],
        hr.normal,
        hr.hitDistance,

        prngState
    );

    int currBounces = 1;

    while(currBounces < maxBounces){
        hr = BVH::trace(ray, nodes, primitives, materialTable, &count);

        ray.redirect(
            materialTable[hr.matIndex],
            hr.normal,
            hr.hitDistance,

            prngState
        );

        currBounces++;

        if(hr.hitDistance < 0.0f){
            break;
        }
    }

    return countsToColor(count);
}
