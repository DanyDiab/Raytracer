#include "../../headers/Scenes/SceneUtil/SceneCostEstimator.hpp"
#include "../../headers/Scenes/SceneLoader.hpp"
#include "../../headers/Camera/RenderFlags.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

constexpr int SAMPLES = 10;
constexpr int FPS = 60;

template <typename T, typename U>
void printVectorTable(
    const std::vector<T>& first,
    const std::vector<U>& second,
    const std::string& firstTitle,
    const std::string& secondTitle
){
    if(first.size() != second.size()){
        throw std::runtime_error("vectors are not the same size");
    }

    const auto toString = [](const auto& value) {
        std::ostringstream stream;
        stream << value;
        return stream.str();
    };

    std::size_t firstWidth = firstTitle.size();
    std::size_t secondWidth = secondTitle.size();
    for(std::size_t i = 0; i < first.size(); ++i){
        firstWidth = std::max(firstWidth, toString(first[i]).size());
        secondWidth = std::max(secondWidth, toString(second[i]).size());
    }

    const auto printBorder = [&]() {
        std::cout << '+' << std::string(firstWidth + 2, '-')
                  << '+' << std::string(secondWidth + 2, '-') << "+\n";
    };
    const auto printRow = [&](const std::string& firstValue, const std::string& secondValue) {
        std::cout << "| " << std::left << std::setw(static_cast<int>(firstWidth)) << firstValue
                  << " | " << std::left << std::setw(static_cast<int>(secondWidth)) << secondValue
                  << " |\n";
    };

    printBorder();
    printRow(firstTitle, secondTitle);
    printBorder();
    for(std::size_t i = 0; i < first.size(); ++i){
        printRow(toString(first[i]), toString(second[i]));
    }
    printBorder();
}


void SceneUtil::estimateSceneCost(Scenes::SceneList sceneToLoad, Scenes::SceneInfo sceneInfo){
    std::vector<int> samplesToEstimate{
        1,5,20,100,500,1000,10000,100000,1000000
    };

    sceneInfo.camera.camInfo.quality.SamplesPerPixel = SAMPLES;

    const auto startTime = std::chrono::steady_clock::now();

    int flags = Flags::RenderFlags::Progress;
    sceneInfo.camera.Render(sceneInfo, flags);
    const auto endTime = std::chrono::steady_clock::now();

    Scenes::advanceSceneFrame(sceneToLoad, sceneInfo, 1.0f / FPS);

    const float totalTime = std::chrono::duration<float>(endTime - startTime).count();

    float avgSampleTime = totalTime / SAMPLES;

    std::vector<float> samplesTimeEstimate;
    for(const auto& sampleCount : samplesToEstimate){
        float estimate = avgSampleTime * sampleCount;

        samplesTimeEstimate.push_back(estimate);
    }

    printVectorTable(
        samplesToEstimate,
        samplesTimeEstimate,
        "Samples",
        "Estimated time (seconds)"
    );
}
