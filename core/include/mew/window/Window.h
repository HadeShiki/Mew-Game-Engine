#pragma once

#include "mew/core/Types.h"

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include <string_view>

class Window {
public:
    Window();
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    bool create(u32 width, u32 height, std::string_view title);
    void pollEvents();
    bool shouldClose() const;
    void setShouldClose(bool value);
    void* nativeHandle() const;
    VkSurfaceKHR surface(VkInstance instance) const;

    i32 width() const;
    i32 height() const;

private:
    GLFWwindow* _handle;
    i32 _width;
    i32 _height;
};
