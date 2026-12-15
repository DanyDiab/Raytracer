#include "../../headers/Camera/PPFX/HeatMapping.cuh"

#include <glm/common.hpp>
#include <glm/ext/quaternion_common.hpp>
#include <glm/ext/vector_float3.hpp>
#include <glm/vec3.hpp>
#include <vector>

struct MinMax {
    int min;
    int max;
};


MinMax findMinMax(glm::vec3* pixels, int numPixels){
    int min, max = 0;

    for(int i = 0; i < numPixels; i++){
        glm::vec3 intensity = pixels[i];

        if(intensity.r  < min) min = intensity.r;

        if(intensity.r > max) max = intensity.r;
    }

    MinMax info{ min = min, max = max};
    return info;
}

glm::vec3 binPercentToColor(int currBin, float percentFromBinBoundary, float binWidth, std::vector<glm::vec3>& binChannels){


    float prevBin = glm::clamp(currBin - 1, 0, static_cast<int>(binChannels.size() - 1));

    glm::vec3 currColor = binChannels[prevBin];

    glm::vec3 nextColor = binChannels[currBin];

    float t = percentFromBinBoundary / binWidth;
    return glm::mix(currColor, nextColor, t);
}

// Black -> Blue -> BlueGreen -> Green -> Yellow -> Red ->Purple -> White
void PPFX::HeatMap::remapToHeat(glm::vec3* pixels, int numPixels){
    MinMax minMax = findMinMax(pixels, numPixels);

    float min = minMax.min;
    float max = minMax.max;

    std::vector<glm::vec3> binChannels = {
        glm::vec3(0),
        glm::vec3(0,0,255),
        glm::vec3(0,255,255),
        glm::vec3(0,255,0),
        glm::vec3(255,255,0),
        glm::vec3(255,0,0),
        glm::vec3(255,0,255),
        glm::vec3(255,255,255)
    };

    // we have 8 bins
    int numBins = binChannels.size();
    float binWidth = 1.0f / numBins;

    for(int i = 0; i < numPixels; i++){
        glm::vec3 curr = pixels[i];

        float percent = (curr.r + min) / (min + max);

        int binNum = glm::floor(percent / binWidth);

        float binBoundary = binNum * binWidth;
        float percentToBinBoundary = percent  - binBoundary;

        pixels[i] = binPercentToColor(binNum, percentToBinBoundary, binWidth, binChannels);
    }
}
