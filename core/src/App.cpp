#include "mew/app/App.h"
#include "mew/core/Logger.h"
#include "mew/core/Clock.h"
#include "mew/window/Window.h"
#include "mew/window/Input.h"
#include "mew/vulkan/VkContext.h"
#include "mew/vulkan/Swapchain.h"
#include "mew/vulkan/CommandPool.h"
#include "mew/vulkan/FrameResources.h"
#include "mew/render/Renderer.h"
#include "mew/ecs/ECS.h"

#include <vulkan/vulkan.hpp>
#include <stdexcept>
#include <vector>
#include <algorithm>
#include <chrono>
#include <thread>

#include "vma_wrapper.h"

App::App()
    : _instance(nullptr)
    , _surface(nullptr)
    , _spriteEntity(NULL_ENTITY)
    , _rotation(0.0f)
    , _running(true) {}

App::~App() {
    cleanup();
    glfwTerminate();
}

bool App::init() {
    if (!glfwInit()) {
        Logger::error("failed to initialize GLFW");
        return false;
    }

    _window.create(1280, 720, "Mew Engine");

    vk::ApplicationInfo appInfo;
    appInfo.pApplicationName = "Mew Game";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.pEngineName = "Mew Engine";
    appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_3;

    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    std::vector<const char*> extensions(glfwExtensions, glfwExtensions + glfwExtensionCount);
    extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

    vk::InstanceCreateInfo createInfo;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();

#if defined(_DEBUG)
    std::vector<const char*> layers = { "VK_LAYER_KHRONOS_validation" };
    createInfo.enabledLayerCount = static_cast<uint32_t>(layers.size());
    createInfo.ppEnabledLayerNames = layers.data();
#endif

    _instance = vk::createInstance(createInfo);
    _surface = static_cast<VkSurfaceKHR>(_window.surface(static_cast<VkInstance>(_instance)));

    auto devices = _instance.enumeratePhysicalDevices();
    if (devices.empty()) {
        throw std::runtime_error("failed to find GPUs with Vulkan support");
    }
    vk::PhysicalDevice physicalDevice = devices[0];
    for (auto& d : devices) {
        if (d.getProperties().deviceType == vk::PhysicalDeviceType::eDiscreteGpu) {
            physicalDevice = d;
            break;
        }
    }

    u32 graphicsQueueFamily = ~0u;
    auto queueFamilies = physicalDevice.getQueueFamilyProperties();
    for (u32 i = 0; i < queueFamilies.size(); ++i) {
        if (queueFamilies[i].queueFlags & vk::QueueFlagBits::eGraphics) {
            graphicsQueueFamily = i;
            break;
        }
    }
    if (graphicsQueueFamily == ~0u) {
        throw std::runtime_error("failed to find graphics queue family");
    }

    vk::DeviceQueueCreateInfo queueCreateInfo;
    queueCreateInfo.queueFamilyIndex = graphicsQueueFamily;
    queueCreateInfo.queueCount = 1;
    float queuePriority = 1.0f;
    queueCreateInfo.pQueuePriorities = &queuePriority;

    vk::DeviceCreateInfo deviceCreateInfo;
    deviceCreateInfo.queueCreateInfoCount = 1;
    deviceCreateInfo.pQueueCreateInfos = &queueCreateInfo;
    std::vector<const char*> deviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    deviceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    deviceCreateInfo.ppEnabledExtensionNames = deviceExtensions.data();

    vk::Device device = physicalDevice.createDevice(deviceCreateInfo);
    vk::Queue graphicsQueue = device.getQueue(graphicsQueueFamily, 0);

    _vkContext.init(std::move(physicalDevice), std::move(device), std::move(graphicsQueue), graphicsQueueFamily);

    _vmaManager.init(
        static_cast<VkInstance>(_instance),
        static_cast<VkPhysicalDevice>(_vkContext.physicalDevice()),
        static_cast<VkDevice>(_vkContext.device())
    );

    int width = _window.width();
    int height = _window.height();
    _swapchain.init(_vkContext.device(), _vkContext.physicalDevice(), _surface, width, height);

    _commandPool.init(_vkContext.device(), _vkContext.graphicsQueueFamily());
    _frameResources.init(_vkContext.device(), _commandPool.handle(), 1);
    _renderer.init(_vmaManager, _vkContext, _swapchain, _commandPool);

    backend_init(width, height);

    _editorUI.init(
        static_cast<VkInstance>(_instance),
        _vmaManager,
        _vkContext,
        _swapchain,
        _commandPool,
        _renderer.renderPass(),
        static_cast<GLFWwindow*>(_window.nativeHandle()),
        static_cast<u32>(_swapchain.images().size())
    );

    _renderer.createViewportFramebuffer(
        static_cast<VkDevice>(_vkContext.device()),
        _editorUI.viewportImageView(),
        _editorUI.viewportSize()
    );

    _running = true;
    return true;
}

int App::run() {
    const f64 fixedDelta = 1.0 / 60.0;

    while (!_window.shouldClose() && _running && _editorUI.isOpen()) {
        auto frameStart = std::chrono::high_resolution_clock::now();

        i32 windowWidth = _window.width();
        i32 windowHeight = _window.height();
        bool minimized = windowWidth <= 0 || windowHeight <= 0;

        bool frameStarted = !minimized;
        if (frameStarted) {
            _editorUI.newFrame(static_cast<GLFWwindow*>(_window.nativeHandle()));
        }
        _window.pollEvents();

        _clock.tick();

        bool updated = false;
        while (_clock.shouldFixedUpdate(fixedDelta)) {
            _clock.consumeFixed(fixedDelta);
            _ecs.updateTransforms();
            backend_update(fixedDelta);
            updated = true;
        }

        windowWidth = _window.width();
        windowHeight = _window.height();
        minimized = windowWidth <= 0 || windowHeight <= 0;

        if (!minimized && (_renderer.swapchainOutOfDate()
            || static_cast<u32>(windowWidth) != _swapchain.extent().width
            || static_cast<u32>(windowHeight) != _swapchain.extent().height)) {
            _renderer.recreateSwapchain(static_cast<u32>(windowWidth), static_cast<u32>(windowHeight));
        }

        if ((updated || _editorUI.isOpen()) && !minimized) {
            _editorUI.update();

            _renderer.beginFrame();

            if (!_renderer.swapchainOutOfDate()) {
                uint32_t count = backend_copy_transforms(_backendTransforms, 4096);
                _backendEntityCount = count;

                for (u32 i = 0; i < count; ++i) {
                    auto& t = _backendTransforms[i];
                    _renderer.drawQuad(
                        {t.position_x, t.position_y},
                        {16.0f, 16.0f},
                        0.0f,
                        {1.0f, 1.0f, 1.0f, 1.0f}
                    );
                }

                _editorUI.render(_renderer.currentCommandBuffer());
                _renderer.endFrame();
                _editorUI.renderDrawData(VK_NULL_HANDLE);

                if (_editorUI.viewportImage() != VK_NULL_HANDLE) {
                    _frameResources.waitForFrame(0);
                    auto viewportCmd = _frameResources.commandBuffer(0);
                    viewportCmd.reset(vk::CommandBufferResetFlagBits::eReleaseResources);
                    vk::CommandBufferBeginInfo beginInfo;
                    viewportCmd.begin(beginInfo);

                    _renderer.renderCubesToViewport(
                        static_cast<VkCommandBuffer>(viewportCmd),
                        _renderer.viewportFramebuffer(),
                        _editorUI.viewportSize(),
                        _editorUI.viewportImage(),
                        _backendTransforms,
                        count
                    );

                    viewportCmd.end();

                    vk::SubmitInfo submitInfo;
                    submitInfo.commandBufferCount = 1;
                    submitInfo.pCommandBuffers = &viewportCmd;
                    _frameResources.resetFence(0);
                    _vkContext.graphicsQueue().submit({submitInfo}, _frameResources.inFlightFence(0));
                }
            } else {
                _editorUI.endFrame();
                _editorUI.renderDrawData(VK_NULL_HANDLE);
            }
        } else if (frameStarted) {
            _editorUI.endFrame();
            _editorUI.renderDrawData(VK_NULL_HANDLE);
        }

        auto frameEnd = std::chrono::high_resolution_clock::now();
        f64 elapsed = std::chrono::duration<f64>(frameEnd - frameStart).count();
        f64 sleepTime = fixedDelta - elapsed;
        if (sleepTime > 0.001) {
            glfwWaitEventsTimeout(sleepTime);
        } else {
            glfwPollEvents();
        }
    }

    return 0;
}

void App::cleanup() {
    if (_vkContext.device()) {
        _vkContext.device().waitIdle();
    }

    _editorUI.cleanup();
    _renderer.cleanup();
    backend_shutdown();

    _frameResources.cleanup();
    _commandPool.cleanup();
    _swapchain.cleanup();

    _vmaManager.shutdown();

    if (_surface) {
        _instance.destroySurfaceKHR(vk::SurfaceKHR(_surface));
        _surface = nullptr;
    }

    _vkContext.cleanup();
}
