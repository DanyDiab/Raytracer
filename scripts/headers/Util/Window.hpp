#pragma once

#ifndef GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_NONE
#endif
#include <GLFW/glfw3.h>

class Window {
    public:
        int createWindow();
        int updateWindow();
        int destroyWindow();


    private:
        GLFWwindow* window;
};
