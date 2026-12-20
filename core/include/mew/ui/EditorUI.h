#pragma once

#include "mew/vulkan/VkContext.h"
#include "mew/vulkan/Swapchain.h"
#include "mew/vulkan/CommandPool.h"
#include "mew/vulkan/FrameResources.h"
#include "mew/backend/backend.h"

#include <vulkan/vulkan.hpp>
#include <GLFW/glfw3.h>

#include <imgui.h>
#include "imgui_spectrum.h"
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>

#include <string>
#include <vector>
#include <array>

#include "imguTheme/mew-theme.h"
#include "imguizmo/ImGuizmo.h"
#pragma warning(push, 0)
#include "imguizmoQuat/imGuIZMOquat.h"
#pragma warning(pop)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#pragma warning(push, 0)
#include "imguiNotify/imgui_notify.h"
#pragma warning(pop)

#include "vma_wrapper.h"

class EditorUI {
public:
    EditorUI();
    ~EditorUI();

    EditorUI(const EditorUI&) = delete;
    EditorUI& operator=(const EditorUI&) = delete;

    void init(
        VkInstance instance,
        VmaManager& vmaManager,
        VkContext& context,
        Swapchain& swapchain,
        CommandPool& commandPool,
        VkRenderPass renderPass,
        GLFWwindow* window,
        u32 imageCount
    );
    void cleanup();

    void newFrame(GLFWwindow* window);
    void endFrame();
    void render(VkCommandBuffer cmd);
    void renderDrawData(VkCommandBuffer cmd);

    void update();
    void renderViewport(VkCommandBuffer cmd, VkRenderPass renderPass, VkFramebuffer framebuffer, VkExtent2D extent);

    bool isOpen() const { return _open; }

    VkDescriptorSet viewportDescriptorSet() const { return _viewportDescriptorSet; }
    VkImageView viewportImageView() const { return _viewportImageView; }
    VkImage viewportImage() const { return _viewportImage; }
    VkExtent2D viewportSize() const { return _viewportSize; }

    void saveLayout();
    void loadLayout();

private:
    void drawDockspace();
    void drawHierarchyWindow();
    void drawInspectorWindow();
    void drawViewportWindow();
    void drawMenuBar();
    void createViewportTexture();
    void destroyViewportTexture();

    VmaManager* _vmaManager;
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

    VkImage _viewportImage;
    VmaAllocation _viewportImageAllocation;
    VkImageView _viewportImageView;
    VkDescriptorSet _viewportDescriptorSet;
    VkExtent2D _viewportSize;
    bool _viewportTextureDirty;

    int _gizmoOperation;
    int _gizmoMode;
    float _gizmoMatrix[16];
};
