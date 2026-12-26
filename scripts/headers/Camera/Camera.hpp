#pragma once

#include "../RayHits/HitRecord.hpp"
#include "../RayHits/Ray.cuh"
#include "../Util/Transform.hpp"
#include "../Hittables/Hittable.cuh"
#include "CamInfo.hpp"
#include "CameraRayGenerationInfo.hpp"

#include <cuda_runtime.h>
#include <glm/vec3.hpp>
#include <memory>
#include <vector>
#include <optional>

namespace Scenes{
    struct SceneInfo;
}

struct ViewportInfo{
    float near;
    float far;
    int width;
    int height;
};

class Camera{
    public:
        Camera(const ViewportInfo vi, const CamInfo camInfo, glm::vec3 pos, glm::quat rot);
        // intilize at 0,0,0, looking down the positive Z (0,0,1)
        Camera(const ViewportInfo vi, const CamInfo camInfo);

        ViewportInfo viewportInfo;
        glm::vec3 viewportPos;
        CamInfo camInfo;

        std::vector<glm::vec3> Render(
            Scenes::SceneInfo& sceneInfo,
            int renderingFlags,
            std::optional<unsigned long long> seed = std::nullopt
        );

        CameraRayGenerationInfo GetRayGenerationInfo() const;

    private:
        Raytracer::Transform transform;
        std::vector<Raytracer::Ray> rays;
        std::vector<Raytracer::HitRecord> hitRecords;


};
