#pragma once

#include <cstdint>

#include "../Interop/CudaHandoffInfo.hpp"
#include "VulkanContext.hpp"
#include "VulkanWindow.hpp"
#include "VulkanInstance.hpp"
#include "VulkanSurface.hpp"
#include "VulkanDevice.hpp"
#include "VulkanExternalBuffer.hpp"
#include "VulkanExternalSemaphore.hpp"
#include "VulkanSwapChain.hpp"
#include "VulkanPipeline.hpp"
#include "VulkanRenderer.hpp"

class Vulkan{
    public:
        Vulkan(std::uint32_t renderWidth, std::uint32_t renderHeight);
        ~Vulkan();

        void run();
        CudaHandoffInfo handoffToCuda();

    private:
        // declaration order is creation order; destruction runs in reverse
        VulkanContext ctx;

        VulkanWindow window;
        VulkanInstance instance;
        VulkanSurface surface;
        VulkanDevice device;
        VulkanExternalBuffer externalBuffer;
        VulkanExternalSemaphore externalSemaphore;
        VulkanSwapChain swapChain;
        VulkanPipeline pipeline;
        VulkanRenderer renderer;
        bool cudaHandoffTaken = false;
};
