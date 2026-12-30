#pragma once

#include <GLFW/glfw3.h>

namespace Input{
    void registerKeyboardInputReader(GLFWwindow* window);
    
    void registerKeyIntoMap(int key);

    void RemoveKeyFromMap(int key);

    bool Pressed(int key);
}







