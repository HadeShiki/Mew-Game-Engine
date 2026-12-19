#include "mew/window/Input.h"

bool Input::_keys[512] = {};
bool Input::_mouseButtons[32] = {};

void Input::update(GLFWwindow* window) {
    for (i32 key = 0; key < 512; ++key) {
        _keys[key] = glfwGetKey(window, key) == GLFW_PRESS;
    }
    for (i32 button = 0; button < 32; ++button) {
        _mouseButtons[button] = glfwGetMouseButton(window, button) == GLFW_PRESS;
    }
}

bool Input::isKeyPressed(i32 key) {
    return key >= 0 && key < 512 && _keys[key];
}

bool Input::isMouseButtonPressed(i32 button) {
    return button >= 0 && button < 32 && _mouseButtons[button];
}

void Input::cursorPosition(f64& x, f64& y) {
    // Implementation omitted intentionally; GLFW cursor pos fetched on demand when needed.
    x = 0.0;
    y = 0.0;
}
