#pragma once

#include "mew/core/Types.h"

#include <GLFW/glfw3.h>

class Input {
public:
    static void update(GLFWwindow* window);
    static bool isKeyPressed(i32 key);
    static bool isMouseButtonPressed(i32 button);
    static void cursorPosition(f64& x, f64& y);

private:
    static bool _keys[512];
    static bool _mouseButtons[32];
};
