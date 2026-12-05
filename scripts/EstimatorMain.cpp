#include "headers/Scenes/SceneLoader.hpp"
#include "headers/Scenes/SceneUtil/SceneCostEstimator.hpp"

#include <exception>
#include <iostream>
#include <utility>

int main() {
    try {
        const Scenes::SceneList sceneToLoad = Scenes::MODELCORNELLBOX;
        Scenes::SceneInfo sceneInfo = Scenes::LoadScene(sceneToLoad);
        SceneUtil::estimateSceneCost(sceneToLoad, std::move(sceneInfo));
    } catch (const std::exception& error) {
        std::cerr << "Scene cost estimation failed: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
