#include "../../headers/Camera/RenderModes/RenderModes.hpp"
#include "../../headers/Camera/RenderFlags.hpp"

#include <optional>
#include <stdexcept>

namespace RenderOptions{

    RenderMode GetRenderMode(int renderingFlags){
        std::optional<RenderMode> selected;

        for(const Flags::RenderOption& option : Flags::kRenderOptions){
            if(option.kind != Flags::OptionKind::RenderMode) continue;
            if(!(renderingFlags & option.bit)) continue;

            if(selected.has_value()){
                throw std::invalid_argument("too many render modes passed: only one of the rendering modes can be set");
            }
            selected = option.mode;
        }

        return selected.value_or(RenderMode::PBR);
    }
}
