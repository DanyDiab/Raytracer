#include <cuda_runtime.h>
#include <cstdio>

#include "../headers/RayHits/HitRecord.hpp"
#include "../headers/Hittables/Hittable.cuh"
#include "../headers/RayHits/Ray.cuh"
#include "../headers/Hittables/Sphere.cuh"
#include "../headers/Hittables/Triangle.cuh"


namespace Raytracer {
    __host__ __device__ Hittable::Hittable(Sphere sphere){
        shapeType = SHAPE_SPHERE;
        this->shape.sphere = sphere;
    }

    __host__ __device__ Hittable::Hittable(Triangle triangle){
        shapeType = SHAPE_TRIANGLE;
        this->shape.triangle = triangle;
    }

    // __host__ __device__ Hittable::Hittable()

    __device__ Raytracer::HitRecord Hittable::rayCollide(const Raytracer::Ray ray) const{
        // printf("Inside Hittable: %f", sphere.radius);
        Raytracer::HitRecord hi{};
        hi.hitDistance = -1.0f;

        float distance = -1.0f;
        switch(shapeType){
            case(SHAPE_SPHERE):{
                distance = SphereRayCollide(shape.sphere, ray);

                break;
            }
            case(SHAPE_TRIANGLE):{
                Raytracer::BACoords barycentric{};
                distance = TriangleRayCollide(shape.triangle, ray, barycentric);

                bool barySet = barycentric.bA != 0.0f || barycentric.bB != 0.0f || barycentric.bC != 0.0f;
                if (distance <= 0.0 || !barySet) break;

                hi.barycentric = glm::vec3(
                    barycentric.bA,
                    barycentric.bB,
                    barycentric.bC
                );

                hi.hasBarycentrics = true;

                break;
            }
            default:{
                printf("Shape Type Not Recognized | how did we get here?!!?!?!?!?!?!?!!!????");
                break;
            }
        }

        hi.hitDistance = distance;
        return hi;
    }

__device__ glm::vec3 Hittable::getShapeNormal(
    const float distance,
    const Raytracer::Ray& ray,
    const glm::vec3& barycentric
) const {
    glm::vec3 normal;
    switch(shapeType){
        case(Raytracer::SHAPE_SPHERE):{
            normal = SphereRayNormal(shape.sphere, ray, distance);

            break;
        }
        case(Raytracer::SHAPE_TRIANGLE):{
            normal = TriangleNormal(shape.triangle, ray, distance, barycentric);
            break;
        }
        default:{
            printf("Shape Type Not Recognized | how did we get here?!!?!?!?!?!?!?!!!????");
            break;
        }
    }

    return normal;
}



}
