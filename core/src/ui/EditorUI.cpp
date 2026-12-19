#include "mew/ui/EditorUI.h"
#include "mew/core/Logger.h"
#include "mew/app/App.h"

#include <GLFW/glfw3.h>
#include <stdexcept>
#include <cstring>
#include <cstdint>

EditorUI::EditorUI()
    : _context(nullptr)
    , _swapchain(nullptr)
    , _commandPool(nullptr)
    , _renderPass(nullptr)
    , _descriptorPool(nullptr)
    , _initialized(false)
    , _open(true)
    , _showDemoWindow(false)
    , _showHierarchy(true)
    , _showInspector(true)
    , _showViewport(true)
    , _showMetrics(false)
    , _selectedEntity(UINT32_MAX) {
    _entityNameBuffer[0] = '\0';
}

EditorUI::~EditorUI() {
    cleanup();
}

void EditorUI::init(
    VkContext& context,
    Swapchain& swapchain,
    CommandPool& commandPool,
    VkRenderPass renderPass,
    GLFWwindow* window,
    u32 imageCount
) {
    (void)imageCount;
    _context = &context;
    _swapchain = &swapchain;
    _commandPool = &commandPool;
    _renderPass = renderPass;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForVulkan(window, true);

    VkDescriptorPoolSize poolSizes[] = {
        {VK_DESCRIPTOR_TYPE_SAMPLER, 1000},
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1000},
        {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 1000},
        {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1000},
        {VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1000},
        {VK_DESCRIPTOR_TYPE_STORAGE_TEXEL_BUFFER, 1000},
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1000},
        {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1000},
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 1000},
        {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC, 1000},
        {VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1000},
    };

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    poolInfo.maxSets = 1000 * IM_ARRAYSIZE(poolSizes);
    poolInfo.poolSizeCount = static_cast<u32>(IM_ARRAYSIZE(poolSizes));
    poolInfo.pPoolSizes = poolSizes;

    VkDevice device = _context->device().operator VkDevice();
    if (vkCreateDescriptorPool(device, &poolInfo, nullptr, &_descriptorPool) != VK_SUCCESS) {
        throw std::runtime_error("failed to create ImGui descriptor pool");
    }

    ImGui_ImplVulkan_InitInfo initInfo{};
    initInfo.Instance = VK_NULL_HANDLE;
    initInfo.PhysicalDevice = static_cast<VkPhysicalDevice>(_context->physicalDevice().operator VkPhysicalDevice());
    initInfo.Device = device;
    initInfo.Queue = static_cast<VkQueue>(_context->graphicsQueue().operator VkQueue());
    initInfo.PipelineCache = VK_NULL_HANDLE;
    initInfo.DescriptorPool = _descriptorPool;
    initInfo.RenderPass = static_cast<VkRenderPass>(_renderPass);
    initInfo.Subpass = 0;
    initInfo.MinImageCount = static_cast<u32>(_swapchain->images().size());
    initInfo.ImageCount = static_cast<u32>(_swapchain->images().size());
    initInfo.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

    ImGui_ImplVulkan_Init(&initInfo);

    VkCommandBuffer cmd = VK_NULL_HANDLE;
    (void)cmd;

    _initialized = true;
}

void EditorUI::cleanup() {
    if (!_initialized) {
        return;
    }
    ImGui_ImplVulkan_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    VkDevice device = _context->device().operator VkDevice();
    if (_descriptorPool) {
        vkDestroyDescriptorPool(device, _descriptorPool, nullptr);
        _descriptorPool = nullptr;
    }

    _initialized = false;
}

void EditorUI::newFrame(GLFWwindow* window) {
    (void)window;
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void EditorUI::render(VkCommandBuffer cmd) {
    ImGui::Render();
    ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), static_cast<VkCommandBuffer>(cmd));
}

void EditorUI::renderDrawData(VkCommandBuffer cmd) {
    if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault(nullptr, static_cast<VkCommandBuffer>(cmd));
    }
}

void EditorUI::update() {
    drawMenuBar();
    drawDockspace();

    if (_showDemoWindow) {
        ImGui::ShowDemoWindow(&_showDemoWindow);
    }
    if (_showMetrics) {
        ImGui::ShowMetricsWindow(&_showMetrics);
    }
    if (_showHierarchy) {
        drawHierarchyWindow();
    }
    if (_showInspector) {
        drawInspectorWindow();
    }
    if (_showViewport) {
        drawViewportWindow();
    }
}

void EditorUI::drawMenuBar() {
    if (ImGui::BeginMenuBar()) {
        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Exit")) {
                _open = false;
            }
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Demo", nullptr, &_showDemoWindow);
            ImGui::MenuItem("Metrics", nullptr, &_showMetrics);
            ImGui::MenuItem("Hierarchy", nullptr, &_showHierarchy);
            ImGui::MenuItem("Inspector", nullptr, &_showInspector);
            ImGui::MenuItem("Viewport", nullptr, &_showViewport);
            ImGui::EndMenu();
        }
        ImGui::EndMenuBar();
    }
}

void EditorUI::drawDockspace() {
    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoDocking |
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoNavFocus |
        ImGuiWindowFlags_NoBackground;

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(viewport->Size);
    ImGui::SetNextWindowViewport(viewport->ID);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));

    ImGui::Begin("Mew Engine Dockspace", nullptr, windowFlags);
    ImGui::PopStyleVar(3);

    ImGuiID dockspaceId = ImGui::GetID("MewDockspace");
    ImGui::DockSpace(dockspaceId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_PassthruCentralNode);

    ImGui::End();
}

void EditorUI::drawHierarchyWindow() {
    ImGui::Begin("Hierarchy", &_showHierarchy);

    if (ImGui::Button("Create Entity")) {
        uint32_t id = backend_create_entity();
        (void)id;
    }

    ImGui::SameLine();
    if (ImGui::Button("Destroy Selected")) {
        if (_selectedEntity != UINT32_MAX) {
            backend_destroy_entity(_selectedEntity);
            _selectedEntity = UINT32_MAX;
        }
    }

    uint32_t count = backend_alive_count();
    ImGui::Text("Entities: %u", count);

    ImGui::Separator();

    uint32_t maxCount = 10000;
    static BackendTransformOutput transforms[10000];
    uint32_t copied = backend_copy_transforms(transforms, maxCount);

    ImGui::BeginChild("HierarchyList", ImVec2(0, 0), true);
    for (uint32_t i = 0; i < copied; i++) {
        ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow;
        if (_selectedEntity == transforms[i].index) {
            flags |= ImGuiTreeNodeFlags_Selected;
        }

        char label[64];
        snprintf(label, sizeof(label), "Entity %u", transforms[i].index);

        bool open = ImGui::TreeNodeEx(label, flags);
        if (ImGui::IsItemClicked()) {
            _selectedEntity = transforms[i].index;
        }

        if (open) {
            ImGui::TreePop();
        }
    }
    ImGui::EndChild();

    ImGui::End();
}

void EditorUI::drawInspectorWindow() {
    ImGui::Begin("Inspector", &_showInspector);

    if (_selectedEntity == UINT32_MAX) {
        ImGui::Text("No entity selected");
        ImGui::End();
        return;
    }

    ImGui::Text("Entity: %u", _selectedEntity);

    ImGui::Separator();
    ImGui::Text("Transform");

    static float pos[3] = {0, 0, 0};
    static float rot[4] = {0, 0, 0, 1};
    static float scale[3] = {1, 1, 1};

    ImGui::DragFloat3("Position", pos, 0.1f);
    ImGui::DragFloat3("Rotation (xyzw)", rot, 0.01f);
    ImGui::DragFloat3("Scale", scale, 0.01f);

    if (ImGui::Button("Apply Transform")) {
        backend_set_transform(
            _selectedEntity,
            pos[0], pos[1], pos[2],
            rot[0], rot[1], rot[2], rot[3],
            scale[0], scale[1], scale[2]
        );
    }

    ImGui::Separator();
    ImGui::Text("Parent");
    static uint32_t parentId = 0;
    static bool parentValid = false;
    ImGui::InputScalar("Parent ID", ImGuiDataType_U32, &parentId);
    ImGui::Checkbox("Has Parent", &parentValid);
    if (ImGui::Button("Set Parent")) {
        backend_set_parent(_selectedEntity, parentId, parentValid);
    }

    ImGui::End();
}

void EditorUI::drawViewportWindow() {
    ImGui::Begin("Viewport", &_showViewport);

    ImVec2 size = ImGui::GetWindowSize();
    ImGui::Text("Viewport: %.0f x %.0f", size.x, size.y);
    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);

    VkExtent2D extent = _swapchain->extent();
    ImGui::Text("Swapchain: %u x %u", extent.width, extent.height);

    ImGui::End();
}
