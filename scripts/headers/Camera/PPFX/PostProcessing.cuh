#pragma once

#include "../RenderModes/RenderModes.hpp"
#include <glm/vec3.hpp>

namespace PPFX{

    // ununsed for now.....
    // could be used for scene effect overrides?
    enum class Effects : std::uint8_t {
        None = 0,
        HeatMap = 1u << 0
    };

    void ApplyProcessing(
        glm::vec3* pixels,
        RenderOptions::RenderMode renderingMode,
        int numRays,
        cudaStream_t stream,
        int spp
    );
}
