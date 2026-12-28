#pragma once
#include <algorithm>
#include <cctype>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>

#include "./RenderModes/RenderModes.hpp"

namespace Flags{

    enum class OptionKind{
        RenderMode,
        Toggle
    };

    struct RenderOption{
        std::string_view arg;
        std::string_view name;
        int bit;
        OptionKind kind;
        std::optional<RenderOptions::RenderMode> mode;
    };

    inline constexpr RenderOption kRenderOptions[] = {
        {"-dn",   "Rendering Mode: Normals",    1 << 0, OptionKind::RenderMode,   RenderOptions::RenderMode::D_NORMALS},
        {"-hm",   "Rendering Mode: HeatMap",    1 << 1, OptionKind::RenderMode,   RenderOptions::RenderMode::D_HEATMAP},
        {"-pro",  "Show Progress",              1 << 2, OptionKind::Toggle, std::nullopt},
        {"-perf", "Show Performance Metrics",   1 << 3, OptionKind::Toggle, std::nullopt},
    };

    inline constexpr int bitFor(std::string_view arg){
        for(const RenderOption& option : kRenderOptions){
            if(option.arg == arg) return option.bit;
        }
        return 0;
    }

    inline int ProcessFlags(int argc, char** argv){
        int numFlags = argc - 1;

        int renderingFlags = 0;
        for(int i = 0; i < numFlags; i++){

            std::string currFlag = argv[i + 1];

            std::transform(currFlag.begin(),currFlag.end(),currFlag.begin(),[](unsigned char c){
                return std::tolower(c);
            });

            for(const RenderOption& option : kRenderOptions){
                if(option.arg != currFlag) continue;

                switch(option.kind){
                    case OptionKind::RenderMode:
                        std::cout << "Set Render Mode: " << option.name << std::endl;
                        break;
                    case OptionKind::Toggle:
                        std::cout << "Render Flag Set: " << option.name << std::endl;
                        break;
                }
                renderingFlags |= option.bit;
            }
        }

        return renderingFlags;
    }
}
