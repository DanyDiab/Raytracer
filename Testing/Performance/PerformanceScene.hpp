#pragma once

#include "Util/TestTypes.hpp"

#include "Scenes/SceneInfo.hpp"

#include <cstddef>
#include <functional>
#include <string>

namespace Performance {

struct PerformanceConfig {
    int width = 960;
    int height = 540;
    int samplesPerPixel = 10;
    int maxBounces = 16;
    unsigned long long seed = 20250308ULL;
    ProjectionType projection = PERSPECTIVE;
};

struct PerformanceScene {
    std::string name;
    Scenes::SceneInfo scene;
    std::size_t primitiveCount = 0;
};

using PerformanceSceneLoader = std::function<PerformanceScene(const PerformanceConfig&)>;

PerformanceScene loadCornellDragonScene(const PerformanceConfig& config);
TestResult profileScene(const PerformanceConfig& config, const PerformanceSceneLoader& loader);

} // namespace Performance
