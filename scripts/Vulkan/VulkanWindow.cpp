#include <stdexcept>
#include <string>
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

#include "../headers/Util/KeyboardInputReader.hpp"
#include "../headers/Vulkan/VulkanWindow.hpp"

VulkanWindow::VulkanWindow(
    VulkanContext& context,
    std::uint32_t renderWidth,
    std::uint32_t renderHeight
) : ctx(context){
    ctx.renderExtent = {renderWidth, renderHeight};

    if(!glfwInit()){
        const char* description = nullptr;
        const int error = glfwGetError(&description);
        throw std::runtime_error(
            "GLFW initialization failed (" + std::to_string(error) + "): " +
            (description ? description : "unknown GLFW error")
        );
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    ctx.window = glfwCreateWindow(
        static_cast<int>(renderWidth),
        static_cast<int>(renderHeight),
        "RayTracer",
        nullptr,
        nullptr
    );
    if(!ctx.window){
        glfwTerminate();
        throw std::runtime_error("GLFW createWindow failed");
    }

    Input::registerKeyboardInputReader(ctx.window);
}

VulkanWindow::~VulkanWindow(){
    glfwDestroyWindow(ctx.window);
    glfwTerminate();
}
