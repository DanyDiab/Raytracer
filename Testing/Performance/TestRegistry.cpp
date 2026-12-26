#include "TestRegistry.hpp"

#include "PerformanceScene.hpp"
#include "TestInstances/SponzaRenderTest.hpp"

#include <string>
#include <utility>

namespace Performance {

std::vector<TestCase> getPerformanceTests(const PerformanceConfig& config) {
    std::vector<TestCase> tests;
    const std::pair<const char*, PerformanceSceneLoader> scenes[] = {
        {"sponza", TestInstances::loadSponzaScene},
        {"cornell_box_dragon", loadCornellDragonScene}
    };

    for (const auto& [sceneName, loader] : scenes) {
        PerformanceConfig sceneConfig = config;
        sceneConfig.projection = PERSPECTIVE;
        tests.push_back({
            std::string(sceneName) + "_perspective",
            [loader, sceneConfig]() {
                return profileScene(sceneConfig, loader);
            }
        });
    }
    return tests;
}

} // namespace Performance
