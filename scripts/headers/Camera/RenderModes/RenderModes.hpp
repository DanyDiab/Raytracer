#pragma once

namespace RenderOptions{
    enum class RenderMode{
        PBR,
        D_NORMALS,
        D_HEATMAP
    };

    RenderMode GetRenderMode(int renderingFlags);
}
