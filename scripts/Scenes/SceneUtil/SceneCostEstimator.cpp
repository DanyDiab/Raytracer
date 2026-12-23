#include "../../headers/Scenes/SceneUtil/SceneCostEstimator.hpp"
#include "../../headers/Scenes/SceneLoader.hpp"
#include "../../headers/Camera/RenderFlags.hpp"

#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

constexpr int SAMPLES = 15;
constexpr int FPS = 30;


enum TIMESIZE{
    MS,
    SECONDS,
    MINUTES,
    HOURS,
    DAYS,
};

struct TimeValue{
    TIMESIZE timeSize;
    float value;
};

const std::map<TIMESIZE, std::string> timeSizeNames{
    {MS, "MS"},
    {SECONDS, "S"},
    {MINUTES, "M"},
    {HOURS, "H"},
    {DAYS, "D"},
};

TimeValue convertToTimeValue(float seconds){
    TimeValue tv;

    float msCutOff = 1.0f;
    float minutesCutOff = 60.0f;
    float hoursCutOff = minutesCutOff * 60.0f;
    float daysCutOff = hoursCutOff * 24.0f;

    if(seconds >= daysCutOff){
        tv.timeSize = DAYS;
        tv.value = seconds / daysCutOff;
    }
    else if(seconds >= hoursCutOff){
        tv.timeSize = HOURS;
        tv.value = seconds / hoursCutOff;
    }
    else if(seconds >= minutesCutOff){
        tv.timeSize = MINUTES;
        tv.value = seconds / minutesCutOff;
    }
    else if(seconds < msCutOff){
        tv.timeSize = MS;
        tv.value = seconds * 1000.0f;
    }
    else{
        tv.timeSize = SECONDS;
        tv.value = seconds;
    }

    return tv;
}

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

    int flags = Flags::bitFor("-pro");
    sceneInfo.camera.Render(sceneInfo, flags);
    const auto endTime = std::chrono::steady_clock::now();

    Scenes::advanceSceneFrame(sceneToLoad, sceneInfo, 1.0f / FPS);

    const float totalTime = std::chrono::duration<float>(endTime - startTime).count();

    float avgSampleTime = totalTime / SAMPLES;

    std::vector<std::string> samplesTimeEstimate;
    for(const auto& sampleCount : samplesToEstimate){
        float estimate = avgSampleTime * sampleCount;

        const TimeValue timeValue = convertToTimeValue(estimate);
        std::ostringstream formattedEstimate;
        formattedEstimate << std::fixed << std::setprecision(2)
                          << timeValue.value << ' ' << timeSizeNames.at(timeValue.timeSize);
        samplesTimeEstimate.push_back(formattedEstimate.str());
    }

    std::cout << "Sample Cost Estimates\n";

    printVectorTable(
        samplesToEstimate,
        samplesTimeEstimate,
        "Samples",
        "Estimated time"
    );
    
    int primtitiveCount = sceneInfo.primitives.shapeList.size();

    std::cout << "Scene Primitive Count: " << primtitiveCount; 
}
