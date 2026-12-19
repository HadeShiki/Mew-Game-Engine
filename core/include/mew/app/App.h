#pragma once

#include "mew/core/Types.h"
#include "mew/ecs/ECS.h"

#include "mew/backend/backend.h"
#include "mew/ui/EditorUI.h"

#include <vulkan/vulkan.hpp>
#include <GLFW/glfw3.h>

#include "mew/window/Window.h"
#include "mew/core/Clock.h"
#include "mew/vulkan/VkContext.h"
#include "mew/vulkan/Swapchain.h"
#include "mew/vulkan/CommandPool.h"
#include "mew/vulkan/FrameResources.h"
#include "mew/render/Renderer.h"

#include "vma_wrapper.h"

class App {
public:
    App();
    ~App();

    bool init();
    int run();

private:
    void cleanup();

    VmaManager _vmaManager;
    vk::Instance _instance;
    VkSurfaceKHR _surface;
    VkContext _vkContext;
    Swapchain _swapchain;
    CommandPool _commandPool;
    FrameResources _frameResources;

    Window _window;
    Clock _clock;

    Renderer _renderer;
    ECS _ecs;
    EditorUI _editorUI;

    Entity _spriteEntity;
    f32 _rotation;
    bool _running;

    BackendTransformOutput _backendTransforms[4096];
    u32 _backendEntityCount;
};
