#include "mew/ui/EditorUI.h"
#include "mew/core/Logger.h"

#include <GLFW/glfw3.h>
#include <stdexcept>
#include <cstring>
#include <cstdint>
#include <fstream>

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
    , _selectedEntity(UINT32_MAX)
    , _viewportImage(VK_NULL_HANDLE)
    , _viewportImageMemory(VK_NULL_HANDLE)
    , _viewportImageView(VK_NULL_HANDLE)
    , _viewportSampler(VK_NULL_HANDLE)
    , _viewportDescriptorSet(VK_NULL_HANDLE)
    , _viewportSize{0, 0}
    , _viewportTextureDirty(true)
    , _gizmoOperation(ImGuizmo::TRANSLATE)
    , _gizmoMode(ImGuizmo::WORLD) {
    _gizmoMatrix[0] = 1.0f; _gizmoMatrix[1] = 0.0f; _gizmoMatrix[2] = 0.0f; _gizmoMatrix[3] = 0.0f;
    _gizmoMatrix[4] = 0.0f; _gizmoMatrix[5] = 1.0f; _gizmoMatrix[6] = 0.0f; _gizmoMatrix[7] = 0.0f;
    _gizmoMatrix[8] = 0.0f; _gizmoMatrix[9] = 0.0f; _gizmoMatrix[10] = 1.0f; _gizmoMatrix[11] = 0.0f;
    _gizmoMatrix[12] = 0.0f; _gizmoMatrix[13] = 0.0f; _gizmoMatrix[14] = 0.0f; _gizmoMatrix[15] = 1.0f;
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
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    mew::ApplyTheme();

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

    createViewportTexture();

    loadLayout();

    _initialized = true;
}

void EditorUI::cleanup() {
    if (!_initialized) {
        return;
    }

    saveLayout();
    destroyViewportTexture();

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

void EditorUI::createViewportTexture() {
    VkDevice device = _context->device().operator VkDevice();
    VkPhysicalDevice physicalDevice = _context->physicalDevice().operator VkPhysicalDevice();
    (void)physicalDevice;
    VkQueue queue = _context->graphicsQueue().operator VkQueue();
    (void)queue;
    VkCommandPool cmdPool = _commandPool->handle();
    (void)cmdPool;

    VkExtent2D extent = _swapchain->extent();
    int w = extent.width > 0 ? extent.width : 1280;
    int h = extent.height > 0 ? extent.height : 720;
    _viewportSize = {static_cast<u32>(w), static_cast<u32>(h)};

    VkImageCreateInfo imageInfo{};
    imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    imageInfo.imageType = VK_IMAGE_TYPE_2D;
    imageInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    imageInfo.extent = {_viewportSize.width, _viewportSize.height, 1};
    imageInfo.mipLevels = 1;
    imageInfo.arrayLayers = 1;
    imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    imageInfo.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    if (vkCreateImage(device, &imageInfo, nullptr, &_viewportImage) != VK_SUCCESS) {
        throw std::runtime_error("failed to create viewport image");
    }

    VkMemoryRequirements memReqs;
    vkGetImageMemoryRequirements(device, _viewportImage, &memReqs);

    VkPhysicalDeviceMemoryProperties memProps;
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &memProps);
    u32 memTypeIndex = ~0u;
    for (u32 i = 0; i < memProps.memoryTypeCount; ++i) {
        if ((memReqs.memoryTypeBits & (1u << i)) && (memProps.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)) {
            memTypeIndex = i;
            break;
        }
    }

    VkMemoryAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    allocInfo.allocationSize = memReqs.size;
    allocInfo.memoryTypeIndex = memTypeIndex;

    if (vkAllocateMemory(device, &allocInfo, nullptr, &_viewportImageMemory) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate viewport image memory");
    }
    vkBindImageMemory(device, _viewportImage, _viewportImageMemory, 0);

    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = _viewportImage;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_R8G8B8A8_UNORM;
    viewInfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

    if (vkCreateImageView(device, &viewInfo, nullptr, &_viewportImageView) != VK_SUCCESS) {
        throw std::runtime_error("failed to create viewport image view");
    }

    VkSamplerCreateInfo samplerInfo{};
    samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    samplerInfo.magFilter = VK_FILTER_LINEAR;
    samplerInfo.minFilter = VK_FILTER_LINEAR;
    samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    samplerInfo.anisotropyEnable = VK_FALSE;
    samplerInfo.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
    samplerInfo.compareEnable = VK_FALSE;
    samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;
    samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    samplerInfo.mipLodBias = 0.0f;
    samplerInfo.maxAnisotropy = 1.0f;
    samplerInfo.minLod = 0.0f;
    samplerInfo.maxLod = 0.0f;

    if (vkCreateSampler(device, &samplerInfo, nullptr, &_viewportSampler) != VK_SUCCESS) {
        throw std::runtime_error("failed to create viewport sampler");
    }

    VkDescriptorSetAllocateInfo allocInfoDS{};
    allocInfoDS.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    allocInfoDS.descriptorPool = _descriptorPool;
    allocInfoDS.descriptorSetCount = 1;

    VkDescriptorSetLayout layout;
    VkDescriptorSetLayoutBinding binding{};
    binding.binding = 0;
    binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings = &binding;

    if (vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &layout) != VK_SUCCESS) {
        throw std::runtime_error("failed to create viewport descriptor set layout");
    }

    if (vkAllocateDescriptorSets(device, &allocInfoDS, &_viewportDescriptorSet) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate viewport descriptor set");
    }

    VkDescriptorImageInfo imageInfoDS{};
    imageInfoDS.sampler = _viewportSampler;
    imageInfoDS.imageView = _viewportImageView;
    imageInfoDS.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    VkWriteDescriptorSet writeDS{};
    writeDS.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    writeDS.dstSet = _viewportDescriptorSet;
    writeDS.dstBinding = 0;
    writeDS.dstArrayElement = 0;
    writeDS.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    writeDS.descriptorCount = 1;
    writeDS.pImageInfo = &imageInfoDS;

    vkUpdateDescriptorSets(device, 1, &writeDS, 0, nullptr);
}

void EditorUI::destroyViewportTexture() {
    VkDevice device = _context->device().operator VkDevice();
    if (_viewportSampler) {
        vkDestroySampler(device, _viewportSampler, nullptr);
        _viewportSampler = VK_NULL_HANDLE;
    }
    if (_viewportImageView) {
        vkDestroyImageView(device, _viewportImageView, nullptr);
        _viewportImageView = VK_NULL_HANDLE;
    }
    if (_viewportImage) {
        vkDestroyImage(device, _viewportImage, nullptr);
        _viewportImage = VK_NULL_HANDLE;
    }
    if (_viewportImageMemory) {
        vkFreeMemory(device, _viewportImageMemory, nullptr);
        _viewportImageMemory = VK_NULL_HANDLE;
    }
    _viewportDescriptorSet = VK_NULL_HANDLE;
    _viewportSize = {0, 0};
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

void EditorUI::renderViewport(VkCommandBuffer cmd, VkRenderPass renderPass, VkFramebuffer framebuffer, VkExtent2D extent) {
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &beginInfo);

    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = _viewportImage;
    barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

    VkRenderPassBeginInfo rpInfo{};
    rpInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    rpInfo.renderPass = renderPass;
    rpInfo.framebuffer = framebuffer;
    rpInfo.renderArea.offset = {0, 0};
    rpInfo.renderArea.extent = extent;
    VkClearValue clearValue{};
    clearValue.color = {{0.1f, 0.1f, 0.15f, 1.0f}};
    rpInfo.clearValueCount = 1;
    rpInfo.pClearValues = &clearValue;

    vkCmdBeginRenderPass(cmd, &rpInfo, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{};
    viewport.x = 0.0f; viewport.y = 0.0f;
    viewport.width = static_cast<float>(extent.width);
    viewport.height = static_cast<float>(extent.height);
    viewport.minDepth = 0.0f; viewport.maxDepth = 1.0f;
    vkCmdSetViewport(cmd, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = {0, 0};
    scissor.extent = extent;
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    vkCmdEndRenderPass(cmd);

    barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

    vkEndCommandBuffer(cmd);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &cmd;
    vkQueueSubmit(_context->graphicsQueue().operator VkQueue(), 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(_context->graphicsQueue().operator VkQueue());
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
        if (ImGui::BeginMenu("Tools")) {
            if (ImGui::MenuItem("Translate", nullptr, _gizmoOperation == ImGuizmo::TRANSLATE)) {
                _gizmoOperation = ImGuizmo::TRANSLATE;
            }
            if (ImGui::MenuItem("Rotate", nullptr, _gizmoOperation == ImGuizmo::ROTATE)) {
                _gizmoOperation = ImGuizmo::ROTATE;
            }
            if (ImGui::MenuItem("Scale", nullptr, _gizmoOperation == ImGuizmo::SCALE)) {
                _gizmoOperation = ImGuizmo::SCALE;
            }
            ImGui::Separator();
            if (ImGui::MenuItem("Local", nullptr, _gizmoMode == ImGuizmo::LOCAL)) {
                _gizmoMode = ImGuizmo::LOCAL;
            }
            if (ImGui::MenuItem("World", nullptr, _gizmoMode == ImGuizmo::WORLD)) {
                _gizmoMode = ImGuizmo::WORLD;
            }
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
    static float rot[3] = {0, 0, 0};
    static float scale[3] = {1, 1, 1};

    ImGui::DragFloat3("Position", pos, 0.1f);
    ImGui::DragFloat3("Rotation (deg)", rot, 0.5f);
    ImGui::DragFloat3("Scale", scale, 0.01f);

    if (ImGui::Button("Apply Transform")) {
        float cx = cosf(rot[1] * 0.0174532925f);
        float sx = sinf(rot[1] * 0.0174532925f);
        float cy = cosf(rot[0] * 0.0174532925f);
        float sy = sinf(rot[0] * 0.0174532925f);
        float cz = cosf(rot[2] * 0.0174532925f);
        float sz = sinf(rot[2] * 0.0174532925f);

        float qx = sx * cy * cz - cx * sy * sz;
        float qy = cx * sy * cz + sx * cy * sz;
        float qz = cx * cy * sz - sx * sy * cz;
        float qw = cx * cy * cz + sx * sy * sz;

        backend_set_transform(
            _selectedEntity,
            pos[0], pos[1], pos[2],
            qx, qy, qz, qw,
            scale[0], scale[1], scale[2]
        );
    }

    ImGui::Separator();
    ImGui::Text("Gizmo");
    if (_gizmoOperation == ImGuizmo::TRANSLATE) ImGui::Text("Operation: Translate");
    else if (_gizmoOperation == ImGuizmo::ROTATE) ImGui::Text("Operation: Rotate");
    else if (_gizmoOperation == ImGuizmo::SCALE) ImGui::Text("Operation: Scale");
    if (_gizmoMode == ImGuizmo::LOCAL) ImGui::Text("Mode: Local");
    else ImGui::Text("Mode: World");

    ImGui::Separator();
    ImGui::Text("Parent");
    static uint32_t parentId = 0;
    static bool parentValid = false;
    ImGui::InputScalar("Parent ID", ImGuiDataType_U32, &parentId);
    ImGui::Checkbox("Has Parent", &parentValid);
    if (ImGui::Button("Set Parent")) {
        backend_set_parent(_selectedEntity, parentId, parentValid ? 1 : 0);
    }

    ImGui::End();
}

void EditorUI::drawViewportWindow() {
    ImGui::Begin("Viewport", &_showViewport);

    ImVec2 canvasPos = ImGui::GetCursorScreenPos();
    ImVec2 canvasSize = ImGui::GetContentRegionAvail();

    if (canvasSize.x < 1.0f || canvasSize.y < 1.0f) {
        ImGui::End();
        return;
    }

    ImGuizmo::SetRect(canvasPos.x, canvasPos.y, canvasSize.x, canvasSize.y);
    ImGuizmo::SetDrawList(ImGui::GetWindowDrawList());

    float view[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, -5, 1
    };
    float proj[16] = {
        2.0f / canvasSize.x, 0, 0, 0,
        0, 2.0f / canvasSize.y, 0, 0,
        0, 0, -1.0f, -1.0f,
        0, 0, -1.0f, 0
    };

    ImGuizmo::SetViewMatrix(view);
    ImGuizmo::SetProjectionMatrix(proj);
    ImGuizmo::SetModelMatrix(_gizmoMatrix);

    if (_selectedEntity != UINT32_MAX) {
        ImGuizmo::Manipulate(view, proj, static_cast<ImGuizmo::OPERATION>(_gizmoOperation),
            static_cast<ImGuizmo::MODE>(_gizmoMode), _gizmoMatrix);
    }

    if (_viewportDescriptorSet != VK_NULL_HANDLE && _viewportSize.width > 0 && _viewportSize.height > 0) {
        ImGui::Image(reinterpret_cast<ImTextureID>(_viewportDescriptorSet), canvasSize, ImVec2(0, 0), ImVec2(1, 1));
    } else {
        ImVec2 center = ImVec2(canvasPos.x + canvasSize.x * 0.5f, canvasPos.y + canvasSize.y * 0.5f);
        ImGui::GetWindowDrawList()->AddText(ImVec2(center.x - 40, center.y - 10), IM_COL32(255, 255, 255, 255), "Viewport");
    }

    ImGui::End();
}

void EditorUI::saveLayout() {
    ImGui::SaveIniSettingsToDisk("mew-editor-layout.ini");
}

void EditorUI::loadLayout() {
    std::ifstream f("mew-editor-layout.ini");
    if (f.good()) {
        ImGui::LoadIniSettingsFromDisk("mew-editor-layout.ini");
    }
}
