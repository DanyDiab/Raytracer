#include "../../headers/Camera/PPFX/HeatMapping.cuh"

#include <climits>
#include <cmath>

// Black -> Blue -> BlueGreen -> Green -> Yellow -> Red -> Purple -> White
__device__ __constant__ float binChannels[8][3] = {
    {0, 0, 0},
    {0, 0, 255},
    {0, 255, 255},
    {0, 255, 0},
    {255, 255, 0},
    {255, 0, 0},
    {255, 0, 255},
    {255, 255, 255}
};

namespace {
    __device__ glm::vec3 binPercentToColor(
        int currBin,
        float percentFromBinBoundary,
        float binWidth
    ) {
        int prevBin = currBin - 1;
        if (prevBin < 0) prevBin = 0;

        glm::vec3 currColor(
            binChannels[prevBin][0],
            binChannels[prevBin][1],
            binChannels[prevBin][2]
        );
        glm::vec3 nextColor(
            binChannels[currBin][0],
            binChannels[currBin][1],
            binChannels[currBin][2]
        );

        float t = percentFromBinBoundary / binWidth;
        return (currColor * (1.0f - t) + nextColor * t) / 255.0f;
    }
}

__global__ void PPFX::HeatMap::initializeMinMax(MinMax* minMax) {
    if (threadIdx.x == 0 && blockIdx.x == 0) {
        minMax->minBits = UINT_MAX;
        minMax->maxBits = 0;
    }
}

__global__ void PPFX::HeatMap::findMinMax(
    const glm::vec3* pixels,
    int numPixels,
    MinMax* minMax
) {
    int index = threadIdx.x + blockDim.x * blockIdx.x;
    if (index >= numPixels) {
        return;
    }

    float intensity = pixels[index].r;
    if (!isfinite(intensity) || intensity < 0.0f) {
        return;
    }

    // These heat-map values are non-negative, so their float bit patterns
    // have the same ordering as unsigned integers.
    unsigned int intensityBits = __float_as_uint(intensity);
    atomicMin(&minMax->minBits, intensityBits);
    atomicMax(&minMax->maxBits, intensityBits);
}

__global__ void PPFX::HeatMap::remapToHeat(
    glm::vec3* pixels,
    int numPixels,
    const MinMax* minMax
) {
    int index = threadIdx.x + blockDim.x * blockIdx.x;
    if (index >= numPixels || minMax->minBits == UINT_MAX) {
        return;
    }

    glm::vec3 curr = pixels[index];
    if (!isfinite(curr.r) || curr.r < 0.0f) {
        return;
    }

    float min = __uint_as_float(minMax->minBits);
    float max = __uint_as_float(minMax->maxBits);

    int numBins = 8;
    float binWidth = 1.0f / numBins;

    float denominator = min + max;
    float percent = denominator == 0.0f
        ? 0.0f
        : (curr.r + min) / denominator;
    percent = fminf(fmaxf(percent, 0.0f), 1.0f);

    int binNum = static_cast<int>(floorf(percent / binWidth));
    if (binNum >= numBins) {
        binNum = numBins - 1;
    }

    float binBoundary = binNum * binWidth;
    float percentToBinBoundary = percent - binBoundary;

    pixels[index] = binPercentToColor(
        binNum,
        percentToBinBoundary,
        binWidth
    );
}
