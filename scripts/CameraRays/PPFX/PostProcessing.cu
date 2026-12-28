#include "../../headers/Camera/PPFX/PostProcessing.cuh"
#include "../../headers/Camera/PPFX/HeatMapping.cuh"
#include "../../headers/Util/RayAveraging.cuh"
#include <glm/vec3.hpp>


void PPFX::ApplyProcessing(
    glm::vec3* pixels,
    RenderOptions::RenderMode renderingMode,
    int numRays,
    cudaStream_t stream,
    int spp
){

    int threads = 256;
    int blocks = (numRays + threads - 1) / threads;

    AverageRayColors<<<blocks, threads, 0, stream>>>(pixels, numRays, spp);

    switch (renderingMode) {
// tone mapping
// Other effects :)
        case RenderOptions::RenderMode::PBR:{
            break;
        };

        case RenderOptions::RenderMode::D_HEATMAP:{
            PPFX::HeatMap::MinMax* minMax = nullptr;
            cudaError_t status = cudaMalloc(&minMax, sizeof(PPFX::HeatMap::MinMax));
            if (status != cudaSuccess) {
                break;
            }

            PPFX::HeatMap::initializeMinMax<<<1, 1, 0, stream>>>(minMax);
            PPFX::HeatMap::findMinMax<<<blocks, threads, 0, stream>>>(
                pixels,
                numRays,
                minMax
            );
            PPFX::HeatMap::remapToHeat<<<blocks, threads, 0, stream>>>(
                pixels,
                numRays,
                minMax
            );

            cudaFree(minMax);
            break;
        }

        case RenderOptions::RenderMode::D_NORMALS:{
            break;
        }

        default:{
            break;
        }
    }
}
