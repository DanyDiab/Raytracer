#pragma once

#include <cstdint>
#include <vector>

namespace Raytracer {
    struct TextureImage {
        int width = 0;
        int height = 0;
        // Decoded, tightly packed RGBA8 pixels.
        std::vector<std::uint8_t> rgba;
    };

    struct Texture {
        // Index into a scene's image table; -1 means unsupported or unavailable.
        std::int32_t imageIndex = -1;
    };
}
