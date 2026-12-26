#include <algorithm>
#include <cmath>
#include <cstddef>
#include <glm/geometric.hpp>
#include <vector>
#include <stack>
#include <cstdio>
#include "../headers/Materials/UVSampler.cuh"
#include "../headers/Hittables/BVH.cuh"
#include "../headers/Hittables/AABB.cuh"

glm::vec3 getShapeCenter(const Raytracer::Hittable& shape){
    glm::vec3 center;
    switch(shape.shapeType){
        case Raytracer::SHAPE_SPHERE:{
            center = shape.shape.sphere.position;
            break;
        }
        case Raytracer::SHAPE_TRIANGLE:{

            glm::vec3 sum = shape.shape.triangle.p1 + shape.shape.triangle.p2 + shape.shape.triangle.p3;
            center = sum / 3.0f;
            break;
        }
    }

    return center;
}

std::vector<Raytracer::Hittable> sortShapes(std::vector<Raytracer::Hittable>& shapes, glm::vec3 axis){
    std::sort(shapes.begin(), shapes.end(), [&axis](const Raytracer::Hittable& a, const Raytracer::Hittable& b){
        glm::vec3 centerA = getShapeCenter(a);
        glm::vec3 centerB = getShapeCenter(b);

        float aScore = glm::length(centerA * axis);
        float bScore = glm::length(centerB * axis);

        return aScore < bScore;
    });
    return shapes;
}

void BVH::BVH::constructBVHRecur(int nodeIndex, std::vector<Raytracer::Hittable>& shapes){
    AABB aabb = AABB(shapes);

    nodes[nodeIndex].aabb = aabb;

    if(shapes.size() <= 1){
        nodes[nodeIndex].childStart = -1;
        primitives.push_back(shapes[0]);
        nodes[nodeIndex].shapeIndex = primitives.size() - 1;
        return;
    }

    glm::vec3 axisToSplit = aabb.getLongestAxis();

    sortShapes(shapes, axisToSplit);

    std::size_t half = glm::floor(shapes.size() / 2.0f);

    std::vector<Raytracer::Hittable>::iterator splitPoint = shapes.begin() + half;

    std::vector<Raytracer::Hittable> left(shapes.begin(), splitPoint);
    std::vector<Raytracer::Hittable> right(splitPoint, shapes.end());

    int leftChildIndex = static_cast<int>(nodes.size());
    int rightChildIndex = leftChildIndex + 1;

    nodes.resize(nodes.size() + 2);
    nodes[nodeIndex].childStart = leftChildIndex;

    constructBVHRecur(leftChildIndex, left);
    constructBVHRecur(rightChildIndex, right);
}


BVH::BVH::BVH(std::vector<Raytracer::Hittable> shapes){
    if(shapes.empty()){
        return;
    }

    nodes.resize(1);
    constructBVHRecur(0, shapes);
}


__device__ Raytracer::HitRecord BVH::trace(
    const Raytracer::Ray ray,
    const BVHNode* nodes,
    const Raytracer::Hittable* primitives,
    const Raytracer::Material* matTable,
    BVHIntersectCount* count
){

    if(nodes == nullptr || primitives == nullptr){
        Raytracer::HitRecord miss{};
        miss.hitDistance = -1.0f;
        miss.matIndex = -1;
        return miss;
    }

    int stack[64];
    int stackPtr = 0;

    stack[stackPtr++] = 0;

    Raytracer::HitRecord closestRecord{};
    int closestShapeIndex = -1;

    closestRecord.hitDistance = INFINITY;

    while(stackPtr > 0){
        const BVHNode& root = nodes[stack[--stackPtr]];
        if(count && count->AABBIntersectCount) (*count->AABBIntersectCount)++;
        float boxDistance = root.aabb.RayCollide(ray);

        if(boxDistance < 0.0f || boxDistance > closestRecord.hitDistance){
            continue;
        }
        // trace this shape
        if(root.childStart < 0){
            const Raytracer::Hittable& shapeHit = primitives[root.shapeIndex];

            Raytracer::HitRecord record = shapeHit.rayCollide(ray);
            if(count && count->primIntersectCount) (*count->primIntersectCount)++;

            if(record.hitDistance < 0.0f) continue;

            if(record.hitDistance < closestRecord.hitDistance){
                if(record.hasBarycentrics){
                    Raytracer::Triangle tri = shapeHit.shape.triangle;
                    record.uv = sampleUV(record.barycentric, tri.uv1, tri.uv2, tri.uv3);
                }
                closestShapeIndex = root.shapeIndex;
                closestRecord = record;
                closestRecord.matIndex = shapeHit.materialIndex;
            }
            continue;
        }

        // add closer child first
        float box1Dist = nodes[root.childStart].aabb.RayCollide(ray);
        float box2Dist = nodes[root.childStart + 1].aabb.RayCollide(ray);

        int child1Closer = box1Dist < box2Dist ? 1 : 0; 
        int child2Closer = box2Dist < box1Dist ? 1 : 0;
        
        int child1 = root.childStart + child1Closer; 
        int child2 = root.childStart + child2Closer;
        
        stack[stackPtr++] = child1;
        stack[stackPtr++] = child2;
    }

    if(closestRecord.hitDistance < INFINITY){
        closestRecord.normal = primitives[closestShapeIndex].getShapeNormal(
            closestRecord.hitDistance,
            ray,
            closestRecord.barycentric
        );
    }
    else{
        closestRecord.hitDistance = -1.0f;
    }

    return closestRecord;
}
