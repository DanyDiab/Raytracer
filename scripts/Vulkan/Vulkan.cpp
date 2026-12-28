#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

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

void Vulkan::run(){
    while(!glfwWindowShouldClose(ctx.window)){
        glfwPollEvents();
        renderer.drawFrame();
    }
}
