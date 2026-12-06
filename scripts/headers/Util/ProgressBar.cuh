#pragma once

#include <chrono>
#include <glm/common.hpp>
#include <iostream>
#include <string>

struct progressInfo{
    float percent;
    int samplesCompleted;
    int totalSamples;
    std::chrono::steady_clock::time_point startTime;
};


inline void CUDART_CB ProgressCallBack(void* userData){
    progressInfo* pi = static_cast<progressInfo*>(userData);
    if(pi->percent >= 1.0f || pi->samplesCompleted >= pi->totalSamples){
        const float totalTime = std::chrono::duration<float>(
            std::chrono::steady_clock::now() - pi->startTime
        ).count();
        const std::string completionText = "* Rendering Complete *";
        const std::string totalTimeText = "Total Time: " + std::to_string(totalTime) + "s";
        const std::size_t contentWidth =
            completionText.size() > totalTimeText.size()
                ? completionText.size()
                : totalTimeText.size();
        const std::string border(contentWidth + 4, '-');

        std::cout << "\033[2K\r+" << border << "+\n"
                  << "|  " << completionText
                  << std::string(contentWidth - completionText.size(), ' ') << "  |\n"
                  << "|  " << totalTimeText
                  << std::string(contentWidth - totalTimeText.size(), ' ') << "  |\n"
                  << "+" << border << "+" << std::endl << std::endl;
        return;
    }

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

    std::cout << "\rRendering Progress | {";
    for(int i = 0; i < barWidth; i++){
        if(i < completedChars){
            std::cout << completed;
        }
        else{
            std::cout << unCompleted;
        }
    }
    std::cout << "} " << static_cast<int>(pi->percent * 100.0f)
              << "% | " << estimatedTimeLeft << "s left | "
              << estimatedTotalTime << "s total" << std::flush;
}
