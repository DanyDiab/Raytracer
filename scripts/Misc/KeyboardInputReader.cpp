#include "../headers/Util/KeyboardInputReader.hpp"

#include <iostream>
#include <string>

namespace {
void onKeyboardInput(GLFWwindow* window, int key, int scancode, int action, int) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }

    if (action != GLFW_PRESS && action != GLFW_RELEASE && action != GLFW_REPEAT) {
        return;
    }

    const char* keyName = glfwGetKeyName(key, scancode);
    const std::string name = keyName ? keyName : std::to_string(key);
    const char* event = action == GLFW_PRESS ? "pressed" :
                        action == GLFW_RELEASE ? "released" : "repeated";
    std::cout << "Key " << name << ' ' << event << '\n';
}
}

void registerKeyboardInputReader(GLFWwindow* window) {
    glfwSetKeyCallback(window, onKeyboardInput);
}
