#pragma once

#include <chrono>
#include <glm/common.hpp>
#include <iostream>

struct progressInfo{
    float percent;
    int samplesCompleted;
    int totalSamples;
    std::chrono::steady_clock::time_point startTime;
};


inline void CUDART_CB ProgressCallBack(void* userData){
    progressInfo* pi = static_cast<progressInfo*>(userData);
    const float elapsedSeconds = std::chrono::duration<float>(
        std::chrono::steady_clock::now() - pi->startTime
    ).count();
    const float estimatedTotalTime =
        elapsedSeconds * pi->totalSamples / pi->samplesCompleted;
    const float estimatedTimeLeft = estimatedTotalTime - elapsedSeconds;

    const char* completed = "█";
    char unCompleted = ' ';

    const int barWidth = 50;
    int completedChars = static_cast<int>(pi->percent * barWidth);

    std::cout << "\rRendering Progress | [";
    for(int i = 0; i < barWidth; i++){
        if(i < completedChars){
            std::cout << completed;
        }
        else{
            std::cout << unCompleted;
        }
    }
    std::cout << "] " << static_cast<int>(pi->percent * 100.0f)
              << "% | " << estimatedTimeLeft << "s left | "
              << estimatedTotalTime << "s total" << std::flush;
    if (pi->samplesCompleted == pi->totalSamples) {
        std::cout << std::endl;
    }
}
