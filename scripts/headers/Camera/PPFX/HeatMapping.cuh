#pragma once

#include <cuda_runtime.h>
#include <glm/vec3.hpp>

namespace PPFX::HeatMap{
    struct MinMax {
        unsigned int minBits;
        unsigned int maxBits;
    };

    __global__ void initializeMinMax(MinMax* minMax);
    __global__ void findMinMax(
        const glm::vec3* pixels,
        int numPixels,
        MinMax* minMax
    );
    __global__ void remapToHeat(
        glm::vec3* pixels,
        int numPixels,
        const MinMax* minMax
    );
}
