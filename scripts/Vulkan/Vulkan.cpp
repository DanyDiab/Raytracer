#include <algorithm>
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include <stdexcept>

#include "../headers/Vulkan/Vulkan.hpp"

Vulkan::Vulkan(std::uint32_t renderWidth, std::uint32_t renderHeight)
    : window(ctx, renderWidth, renderHeight),
      instance(ctx),
      surface(ctx),
      device(ctx),
      externalBuffer(ctx),
      externalSemaphore(ctx),
      swapChain(ctx),
      pipeline(ctx),
      renderer(ctx){}

Vulkan::~Vulkan(){
    vkDeviceWaitIdle(ctx.Ldevice);
}

CudaHandoffInfo Vulkan::handoffToCuda(){
    if(cudaHandoffTaken){
        throw std::runtime_error("CUDA handoff has already been taken");
    }
    if(externalBuffer.exportedMemoryFd() < 0 || externalSemaphore.exportedSemaphoreFd() < 0){
        throw std::runtime_error("Vulkan CUDA handoff resources are not available");
    }

    auto getPhysicalDeviceProperties2 = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2KHR>(
        vkGetInstanceProcAddr(ctx.instance, "vkGetPhysicalDeviceProperties2KHR")
    );
    if(getPhysicalDeviceProperties2 == nullptr){
        throw std::runtime_error("vkGetPhysicalDeviceProperties2KHR is unavailable");
    }

    VkPhysicalDeviceIDPropertiesKHR deviceIdProperties{};
    deviceIdProperties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES_KHR;

    VkPhysicalDeviceProperties2KHR deviceProperties{};
    deviceProperties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2_KHR;
    deviceProperties.pNext = &deviceIdProperties;
    getPhysicalDeviceProperties2(ctx.Pdevice, &deviceProperties);

    CudaHandoffInfo handoffInfo{};
    std::copy_n(
        deviceIdProperties.deviceUUID,
        handoffInfo.vulkanDeviceUuid.size(),
        handoffInfo.vulkanDeviceUuid.begin()
    );
    handoffInfo.externalMemoryAllocationSize = externalBuffer.allocationSize();
    handoffInfo.externalBufferSize = externalBuffer.size();
    handoffInfo.externalMemoryDedicated = true;
    handoffInfo.swapRedBlue =
        ctx.swapChainInfo.swapChainImageFormat == VK_FORMAT_B8G8R8A8_UNORM ||
        ctx.swapChainInfo.swapChainImageFormat == VK_FORMAT_B8G8R8A8_SRGB;
    handoffInfo.externalMemoryFd = externalBuffer.releaseExportedMemoryFd();
    handoffInfo.externalSemaphoreFd = externalSemaphore.releaseExportedSemaphoreFd();
    cudaHandoffTaken = true;
    return handoffInfo;
}

void Vulkan::run(){
    while(!glfwWindowShouldClose(ctx.window)){
        glfwPollEvents();
        renderer.drawFrame(externalBuffer.buffer(), externalSemaphore.semaphore());
    }

    if(vkDeviceWaitIdle(ctx.Ldevice) != VK_SUCCESS){
        throw std::runtime_error("failed to wait for Vulkan work before CUDA interop teardown");
    }
}
