#include "../headers/Util/KeyboardInputReader.hpp"
#include "GLFW/glfw3.h"

#include <iostream>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace {

    std::unordered_map<int, int> keyMap;

    void onKeyboardInput(GLFWwindow* window, int key, int scancode, int action, int) {
        if(!keyMap.contains(key)) return;

        keyMap[key] = action;
    }
}

void Input::registerKeyIntoMap(int key){
    if(keyMap.contains(key)){
        return;
    }

    keyMap[key] = GLFW_RELEASE;
}

void Input::RemoveKeyFromMap(int key){
    if(!keyMap.contains(key)){
        return;
    }

    keyMap.erase(key);
}

bool Input::Pressed(int key){
    if(!keyMap.contains(key)) return false;

    return keyMap[key] == GLFW_PRESS;
}

void Input::registerKeyboardInputReader(GLFWwindow* window) {
    glfwSetKeyCallback(window, onKeyboardInput);
}
