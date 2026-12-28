#include <cstdio>
#include <glm/common.hpp>
#include <glm/exponential.hpp>
#include <glm/ext/quaternion_geometric.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/geometric.hpp>
#include <glm/trigonometric.hpp>

#include "../headers/RayHits/Ray.cuh"
#include "../headers/Hittables/Hittable.cuh"
#include "../headers/RayHits/HitRecord.hpp"
#include "../headers/Camera//CameraRayGenerationInfo.hpp"
#include "../headers/Materials/Material.hpp"
#include "../headers/Util/PRNG.cuh"

__device__ Raytracer::HitRecord Raytracer::Ray::RayIntersectShapes(Raytracer::Hittable* hittables, const int numHittables){
    Raytracer::HitRecord closestRecord{};
    closestRecord.hitDistance = -1.0f;
    Raytracer::Hittable closestShape;

    bool hit = false;
    // found closer hit point
    for(int i = 0; i < numHittables; i++){
        Raytracer::Hittable shape = hittables[i];
        Raytracer::HitRecord rayHR = shape.rayCollide(*this);

        if(rayHR.hitDistance < -.999999f || rayHR.hitDistance < 0.001f) continue;

        // found better hit
        if((closestRecord.hitDistance == -1.0f) || rayHR.hitDistance < closestRecord.hitDistance){
            hit = true;

            closestShape = shape;
            closestRecord = rayHR;
            closestRecord.matIndex = shape.materialIndex;
        }
    }

    if (hit) {
        closestRecord.normal = closestShape.getShapeNormal(
            closestRecord.hitDistance,
            *this,
            closestRecord.barycentric
        );
    }

    return closestRecord;
}

__device__ Raytracer::Ray Raytracer::generateRayWithDeviation(
    CameraRayGenerationInfo camInfo,
    double currTime,
    int index,
    curandState_t* prngState
){
    const float jitterScale = camInfo.useJitter ? 1.0f : 0.0f;
    glm::vec3 deviation = PRNG::randomUnitVec(prngState) * jitterScale;

    int rasterX = index % camInfo.width;
    int rasterY = index / camInfo.width;

    Raytracer::Ray ray;

    switch(camInfo.camInfo.projection.projType){
        case ORTHOGRAPHIC:{
            glm::vec3 pixelPos = camInfo.camPos +
                (camInfo.up * (rasterY + camInfo.botOffset + deviation.y))
                + (camInfo.right * (rasterX + camInfo.leftOffset +  deviation.x));

            glm::vec3 origin = pixelPos;

            glm::vec3 dir = camInfo.forward;

            ray.dir = dir;
            ray.origin = origin;
            break;
        }
        case PERSPECTIVE:{
            // add .5 to be in the middle of the pixel
            float NDCx = (static_cast<float>(rasterX + deviation.x) + .5f) / camInfo.width;
            float NDCy = (static_cast<float>(rasterY + deviation.y) + .5f) / camInfo.height;

            float screenSpaceX = (NDCx * 2) - 1;
            // flip Y to match screen space
            float screenSpaceY = 1 - (NDCy * 2);

            float aspectRatio = static_cast<float>(camInfo.width) / camInfo.height;

            float fovRadians = glm::radians(camInfo.camInfo.projection.fov);
            float fovScaler = tan(fovRadians * .5f);


            float pixelX = screenSpaceX * aspectRatio * fovScaler;
            float pixelY = screenSpaceY * fovScaler;

            glm::vec3 notNormal = glm::vec3(camInfo.forward + (camInfo.right * pixelX) + (camInfo.up * pixelY));
            glm::vec3 camPlanePos = glm::normalize(notNormal);

            glm::vec3 origin = camInfo.camPos;
            glm::vec3 dir = camPlanePos;

            ray.dir = dir;
            ray.origin = origin;
            break;
        }
        default:
            printf("unkown cam type");
            break;

    }

    return ray;
}


__device__ glm::vec3 diffuseScatterDir(glm::vec3 normal, curandState_t* state){
    return  normal + PRNG::randomUnitVecSameHemisphere(normal, state);
}

__device__ glm::vec3 reflect(glm::vec3 incidentAngle, glm::vec3 normal){
    // subtract height twice and translate

    return incidentAngle - (2 * glm::dot(incidentAngle, normal) * normal);
}


inline __device__ glm::vec3 metallicScatterDir(glm::vec3 incidentAngle, glm::vec3 normal, float roughness, curandState_t* state){
    glm::vec3 reflectDir = reflect(incidentAngle, normal);
    // add rand scaled by roughness
    glm::vec3 fuzz = PRNG::randomUnitVec(state) * roughness;
    glm::vec3 dir = reflectDir + fuzz;

    return dir;
}

inline __device__ float shlickReflectance(float IOR, float cos){


    float clampedCos = glm::clamp(cos, 0.0f, 1.0f);
    float r0 = (1 - IOR) / (1 + IOR);

    float r = r0 * r0;

    return r + (1-r) * glm::pow(1 - clampedCos, 5);
}

// IOR = index of refraction
// flag indicaets if refraction was allowed or not
inline __device__ glm::vec3 dielctricScatterDir(float IOR, glm::vec3 incidentAngle, glm::vec3 normal, curandState_t* state){

    float rawCos = glm::dot(incidentAngle, normal);

    glm::vec3 correctedNormal = normal;
    float correctedCos;

    // entering, assuming from AIR
    float etaDiff;
    if(rawCos < 0){
        etaDiff = 1.0f/IOR;
        correctedCos = -rawCos;
    }
    // exiting (once again assuming air)
    else{
        correctedNormal = -normal;
        etaDiff = IOR;
        correctedCos = rawCos;
    }

    float angleOfIncidence = glm::min(glm::dot(-incidentAngle, correctedNormal), 1.0f);

    glm::vec3 perp = etaDiff * (incidentAngle + angleOfIncidence * correctedNormal);

    // check total internal reflection
    float k = 1.0f - glm::dot(perp,perp);


    bool shouldReflect = k < 0.0f ? true : shlickReflectance(etaDiff, correctedCos) > PRNG::randFloat(state);
    if(shouldReflect){
        // must reflect
        glm::vec3 newDir = reflect(incidentAngle, correctedNormal);
        return newDir;
    }

    glm::vec3 parallel = -glm::sqrt(glm::abs(k)) * correctedNormal;
    glm::vec3 refractedDir = parallel + perp;
    return refractedDir;
}

__device__ glm::vec3 Raytracer::Ray::determineScatterDirection(
    const Raytracer::Material& mat,
    const glm::vec3& norm,
    curandState_t* state
){
    float randT = PRNG::randFloat(state);

    if(randT <  mat.transmission){
        // dielectric
        return dielctricScatterDir(mat.IOR, this->dir, norm, state);
    }

    bool metallicScatter = randT <  mat.metallic;

    if(metallicScatter){
        float roughness = mat.roughness;
        return metallicScatterDir(this->dir, norm, roughness,state);
    }
    else{
        return diffuseScatterDir(norm, state);
    }
}

__device__ void Raytracer::Ray::redirect(
    const Raytracer::Material& matHit,
    const glm::vec3& normal,
    const float hitDistance,

    curandState_t* prngState
){
    glm::vec3 hitPoint = (this->dir * hitDistance) + this->origin;

    this->dir = determineScatterDirection(matHit, normal, prngState);
    this->origin = hitPoint + (this->dir * .001f);
}
