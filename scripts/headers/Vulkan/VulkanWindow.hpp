#pragma once

#include <cstdint>

#include "VulkanContext.hpp"

class VulkanWindow{
    public:
        VulkanWindow(VulkanContext& context, std::uint32_t renderWidth, std::uint32_t renderHeight);
        ~VulkanWindow();

    private:
        VulkanContext& ctx;
};
