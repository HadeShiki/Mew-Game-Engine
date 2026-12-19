#include "mew/window/Window.h"
#include "mew/window/Input.h"

#include <stdexcept>

Window::Window()
    : _handle(nullptr)
    , _width(0)
    , _height(0) {}

Window::~Window() {
    if (_handle) {
        glfwDestroyWindow(_handle);
    }
}

bool Window::create(u32 width, u32 height, std::string_view title) {
    if (!glfwInit()) {
        return false;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    _handle = glfwCreateWindow(static_cast<i32>(width), static_cast<i32>(height), title.data(), nullptr, nullptr);
    if (!_handle) {
        return false;
    }

    _width = static_cast<i32>(width);
    _height = static_cast<i32>(height);
    glfwSetWindowUserPointer(_handle, this);

    glfwSetFramebufferSizeCallback(_handle, [](GLFWwindow* handle, i32 w, i32 h) {
        auto* self = static_cast<Window*>(glfwGetWindowUserPointer(handle));
        self->_width = w;
        self->_height = h;
    });

    return true;
}

void Window::pollEvents() {
    glfwPollEvents();
    Input::update(_handle);
}

bool Window::shouldClose() const {
    return glfwWindowShouldClose(_handle);
}

void Window::setShouldClose(bool value) {
    glfwSetWindowShouldClose(_handle, value ? GLFW_TRUE : GLFW_FALSE);
}

void* Window::nativeHandle() const {
    return _handle;
}

VkSurfaceKHR Window::surface(VkInstance instance) const {
    VkSurfaceKHR surface;
    if (glfwCreateWindowSurface(instance, _handle, nullptr, &surface) != VK_SUCCESS) {
        throw std::runtime_error("failed to create window surface");
    }
    return surface;
}

i32 Window::width() const {
    return _width;
}

i32 Window::height() const {
    return _height;
}
