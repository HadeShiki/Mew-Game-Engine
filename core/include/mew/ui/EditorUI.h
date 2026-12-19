#pragma once

#include "mew/vulkan/VkContext.h"
#include "mew/vulkan/Swapchain.h"
#include "mew/vulkan/CommandPool.h"
#include "mew/vulkan/FrameResources.h"
#include "mew/backend/backend.h"

#include <vulkan/vulkan.hpp>
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>

#include <string>
#include <vector>

class EditorUI {
public:
    EditorUI();
    ~EditorUI();

    EditorUI(const EditorUI&) = delete;
    EditorUI& operator=(const EditorUI&) = delete;

    void init(
        VkContext& context,
        Swapchain& swapchain,
        CommandPool& commandPool,
        VkRenderPass renderPass,
        GLFWwindow* window,
        u32 imageCount
    );
    void cleanup();

    void newFrame(GLFWwindow* window);
    void render(VkCommandBuffer cmd);
    void renderDrawData(VkCommandBuffer cmd);

    void update();

    bool isOpen() const { return _open; }

private:
    void drawDockspace();
    void drawHierarchyWindow();
    void drawInspectorWindow();
    void drawViewportWindow();
    void drawMenuBar();

    VkContext* _context;
    Swapchain* _swapchain;
    CommandPool* _commandPool;
    VkRenderPass _renderPass;
    VkDescriptorPool _descriptorPool;
    bool _initialized;
    bool _open;

    bool _showDemoWindow;
    bool _showHierarchy;
    bool _showInspector;
    bool _showViewport;
    bool _showMetrics;

    u32 _selectedEntity;
    char _entityNameBuffer[256];
};
