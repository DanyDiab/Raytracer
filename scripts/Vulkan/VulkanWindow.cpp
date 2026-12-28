#include <stdexcept>
#include <string>
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

#include "../headers/Vulkan/VulkanWindow.hpp"

VulkanWindow::VulkanWindow(VulkanContext& context) : ctx(context){
    if(!glfwInit()){
        const char* description = nullptr;
        const int error = glfwGetError(&description);
        throw std::runtime_error(
            "GLFW initialization failed (" + std::to_string(error) + "): " +
            (description ? description : "unknown GLFW error")
        );
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    ctx.window = glfwCreateWindow(960, 540, "RayTracer", nullptr, nullptr);
    if(!ctx.window){
        glfwTerminate();
        throw std::runtime_error("GLFW createWindow failed");
    }
}

VulkanWindow::~VulkanWindow(){
    glfwDestroyWindow(ctx.window);
    glfwTerminate();
}
