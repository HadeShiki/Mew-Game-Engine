#include "mew/render/Renderer.h"
#include "mew/core/Logger.h"

#include <vulkan/vulkan.h>
#include <cstring>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <array>

Renderer::Renderer()
    : _vmaManager(nullptr)
    , _context(nullptr)
    , _swapchain(nullptr)
    , _commandPool(nullptr)
    , _device(nullptr)
    , _currentImageIndex(0)
    , _currentCommandBuffer(nullptr)
    , _viewportFramebuffer(VK_NULL_HANDLE)
    , _viewportImageView(VK_NULL_HANDLE)
    , _viewportDepthImage(VK_NULL_HANDLE)
    , _viewportDepthImageView(VK_NULL_HANDLE)
    , _viewportDepthAllocation(VK_NULL_HANDLE)
    , _viewportExtent{0, 0}
    , _viewportVertexBuffer{}
    , _viewportVertexBufferMapped(nullptr)
    , _viewportUniformBuffer{}
    , _viewportUniformBufferMapped(nullptr)
    , _viewportDescriptorSet(nullptr)
    , _viewportPipeline(nullptr)
    , _viewportPipelineLayout(nullptr)
    , _currentFrameQuadCount(0)
    , _currentFrameIndex(0)
    , _initialized(false)
    , _swapchainOutOfDate(false) {}

Renderer::~Renderer() {
    cleanup();
}

void Renderer::init(VmaManager& vmaManager, VkContext& context, Swapchain& swapchain, CommandPool& commandPool) {
    _vmaManager = &vmaManager;
    _context = &context;
    _swapchain = &swapchain;
    _commandPool = &commandPool;
    _device = context.device();

    createRenderPass();
    createViewportRenderPass();
    createDescriptorSetLayout();
    createGraphicsPipeline();
    createFramebuffers();
    createVertexBuffers();
    createUniformBuffers();
    createDescriptorPool();
    createDescriptorSets();

    _frameResources.init(_device, _commandPool->handle(), MAX_FRAMES_IN_FLIGHT);
    createSyncObjects();

    _camera.setOrtho(0.0f, static_cast<f32>(_swapchain->extent().width), 0.0f, static_cast<f32>(_swapchain->extent().height));
    _camera.setPosition(glm::vec2(0.0f));

    _initialized = true;
}

void Renderer::cleanup() {
    if (!_initialized) {
        return;
    }

    _device.waitIdle();

    _frameResources.cleanup();
    destroySyncObjects();

    _device.destroyPipeline(_pipeline);
    _device.destroyPipelineLayout(_pipelineLayout);

    if (_viewportPipeline) {
        _device.destroyPipeline(_viewportPipeline);
    }
    if (_viewportPipelineLayout) {
        _device.destroyPipelineLayout(_viewportPipelineLayout);
    }
    _device.destroyRenderPass(_renderPass);
    _device.destroyRenderPass(_viewportRenderPass);

    for (auto renderPass : _retiredRenderPasses) {
        _device.destroyRenderPass(renderPass);
    }
    _retiredRenderPasses.clear();

    if (_viewportFramebuffer != VK_NULL_HANDLE) {
        _device.destroyFramebuffer(_viewportFramebuffer);
        _viewportFramebuffer = VK_NULL_HANDLE;
    }

    if (_viewportDepthImageView) {
        _device.destroyImageView(_viewportDepthImageView);
        _viewportDepthImageView = VK_NULL_HANDLE;
    }
    if (_viewportDepthImage != VK_NULL_HANDLE) {
        _vmaManager->destroyImage(_viewportDepthImage, _viewportDepthAllocation);
        _viewportDepthImage = VK_NULL_HANDLE;
        _viewportDepthAllocation = VK_NULL_HANDLE;
    }

    _viewportImageView = VK_NULL_HANDLE;
    _viewportExtent = vk::Extent2D{0, 0};

    for (auto& framebuffer : _framebuffers) {
        _device.destroyFramebuffer(framebuffer);
    }
    _framebuffers.clear();

    _device.destroyDescriptorPool(_descriptorPool);
    _device.destroyDescriptorSetLayout(_descriptorSetLayout);

    for (size_t i = 0; i < _uniformBuffers.size(); ++i) {
        _vmaManager->unmapMemory(_uniformBuffers[i].allocation);
        _vmaManager->destroyBuffer(_uniformBuffers[i].buffer, _uniformBuffers[i].allocation);
    }
    _uniformBuffers.clear();
    _uniformBufferMapped.clear();

    if (_viewportUniformBuffer.buffer != VK_NULL_HANDLE) {
        _vmaManager->unmapMemory(_viewportUniformBuffer.allocation);
        _vmaManager->destroyBuffer(_viewportUniformBuffer.buffer, _viewportUniformBuffer.allocation);
        _viewportUniformBuffer = {};
        _viewportUniformBufferMapped = nullptr;
    }
    _viewportDescriptorSet = nullptr;

    for (size_t i = 0; i < _vertexBuffers.size(); ++i) {
        _vmaManager->unmapMemory(_vertexBuffers[i].allocation);
        _vmaManager->destroyBuffer(_vertexBuffers[i].buffer, _vertexBuffers[i].allocation);
    }
    _vertexBuffers.clear();
    _vertexBufferMapped.clear();

    if (_viewportVertexBuffer.buffer != VK_NULL_HANDLE) {
        _vmaManager->unmapMemory(_viewportVertexBuffer.allocation);
        _vmaManager->destroyBuffer(_viewportVertexBuffer.buffer, _viewportVertexBuffer.allocation);
        _viewportVertexBuffer = {};
        _viewportVertexBufferMapped = nullptr;
    }

    _currentFrameQuadCount = 0;
    _initialized = false;
    _swapchainOutOfDate = false;
}

void Renderer::recreateSwapchain(u32 width, u32 height) {
    if (!_initialized) {
        return;
    }

    _device.waitIdle();

    if (_viewportFramebuffer != VK_NULL_HANDLE) {
        _device.destroyFramebuffer(_viewportFramebuffer);
        _viewportFramebuffer = VK_NULL_HANDLE;
    }

    for (auto& framebuffer : _framebuffers) {
        _device.destroyFramebuffer(framebuffer);
    }
    _framebuffers.clear();

    _device.destroyPipeline(_pipeline);
    _pipeline = nullptr;

    if (_viewportPipeline) {
        _device.destroyPipeline(_viewportPipeline);
        _viewportPipeline = nullptr;
    }
    if (_viewportPipelineLayout) {
        _device.destroyPipelineLayout(_viewportPipelineLayout);
        _viewportPipelineLayout = nullptr;
    }

    for (size_t i = 0; i < _uniformBuffers.size(); ++i) {
        _vmaManager->unmapMemory(_uniformBuffers[i].allocation);
        _vmaManager->destroyBuffer(_uniformBuffers[i].buffer, _uniformBuffers[i].allocation);
    }
    _uniformBuffers.clear();
    _uniformBufferMapped.clear();

    if (_viewportUniformBuffer.buffer != VK_NULL_HANDLE) {
        _vmaManager->unmapMemory(_viewportUniformBuffer.allocation);
        _vmaManager->destroyBuffer(_viewportUniformBuffer.buffer, _viewportUniformBuffer.allocation);
        _viewportUniformBuffer = {};
        _viewportUniformBufferMapped = nullptr;
    }

    _device.destroyDescriptorPool(_descriptorPool);
    _descriptorPool = nullptr;
    _descriptorSets.clear();
    _viewportDescriptorSet = nullptr;

    destroySyncObjects();

    vk::Format oldFormat = _swapchain->format();
    _swapchain->recreate(static_cast<i32>(width), static_cast<i32>(height));
    createSyncObjects();

    if (_swapchain->format() != oldFormat) {
        _retiredRenderPasses.push_back(_renderPass);
        _retiredRenderPasses.push_back(_viewportRenderPass);
        _renderPass = nullptr;
        _viewportRenderPass = nullptr;
        createRenderPass();
        createViewportRenderPass();
    }

    createGraphicsPipeline();
    createFramebuffers();
    createUniformBuffers();
    createDescriptorPool();
    createDescriptorSets();

    _camera.setOrtho(0.0f, static_cast<f32>(_swapchain->extent().width), 0.0f, static_cast<f32>(_swapchain->extent().height));

    if (_viewportImageView != VK_NULL_HANDLE) {
        createViewportFramebuffer(static_cast<VkDevice>(_device), _viewportImageView, _viewportExtent);
        if (_viewportPipeline == nullptr) {
            createViewportPipeline();
        }
    }

    _currentImageIndex = 0;
    _swapchainOutOfDate = false;
}

bool Renderer::swapchainOutOfDate() const {
    return _swapchainOutOfDate;
}

u32 Renderer::beginFrame() {
    _currentFrameIndex = (_currentFrameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
    u32 frame = _currentFrameIndex;
    _frameResources.waitForFrame(frame);

    u32 imageIndex = 0;
    auto result = _device.acquireNextImageKHR(_swapchain->handle(), ~0ULL, _imageAvailableSemaphores[frame], nullptr, &imageIndex);
    if (result == vk::Result::eErrorOutOfDateKHR) {
        _swapchainOutOfDate = true;
        return 0;
    }
    if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
        throw std::runtime_error("failed to acquire swapchain image");
    }

    _currentImageIndex = imageIndex;

    auto cmd = _frameResources.commandBuffer(frame);
    _currentCommandBuffer = static_cast<VkCommandBuffer>(cmd);
    cmd.reset(vk::CommandBufferResetFlagBits::eReleaseResources);

    vk::CommandBufferBeginInfo beginInfo;
    cmd.begin(beginInfo);

    vk::RenderPassBeginInfo renderPassInfo;
    renderPassInfo.renderPass = _renderPass;
    renderPassInfo.framebuffer = _framebuffers[imageIndex];
    renderPassInfo.renderArea.offset = vk::Offset2D{0, 0};
    renderPassInfo.renderArea.extent = _swapchain->extent();
    std::array<float, 4> clearColor = {0.1f, 0.1f, 0.15f, 1.0f};
    vk::ClearValue clearValue;
    clearValue.color = vk::ClearColorValue(clearColor);
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearValue;

    cmd.beginRenderPass(renderPassInfo, vk::SubpassContents::eInline);
    cmd.bindPipeline(vk::PipelineBindPoint::eGraphics, _pipeline);
    cmd.bindVertexBuffers(0, _vertexBuffers[frame].buffer, vk::DeviceSize{0});
    cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, _pipelineLayout, 0, 1, &_descriptorSets[imageIndex], 0, nullptr);

    glm::mat4 viewProjection = _camera.viewProjection();
    std::memcpy(_uniformBufferMapped[imageIndex], &viewProjection, sizeof(viewProjection));
    _currentFrameQuadCount = 0;

    return imageIndex;
}

void Renderer::endFrame() {
    u32 frame = _currentFrameIndex;
    auto cmd = _frameResources.commandBuffer(frame);
    cmd.endRenderPass();
    cmd.end();

    vk::Semaphore imageAvailable = _imageAvailableSemaphores[frame];
    vk::Semaphore renderFinished = _renderFinishedSemaphores[_currentImageIndex];

    vk::PipelineStageFlags waitStages[] = {vk::PipelineStageFlagBits::eColorAttachmentOutput};
    vk::SubmitInfo submitInfo;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &imageAvailable;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &cmd;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &renderFinished;

    _vmaManager->flushAllocation(_uniformBuffers[_currentImageIndex].allocation);
    _vmaManager->flushAllocation(_vertexBuffers[frame].allocation);

    _frameResources.resetFence(frame);
    _context->graphicsQueue().submit({submitInfo}, _frameResources.inFlightFence(frame));

    vk::PresentInfoKHR presentInfo;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = &renderFinished;
    presentInfo.swapchainCount = 1;
    vk::SwapchainKHR swapchainHandle = _swapchain->handle();
    presentInfo.pSwapchains = &swapchainHandle;
    presentInfo.pImageIndices = &_currentImageIndex;

    auto presentResult = _context->graphicsQueue().presentKHR(presentInfo);
    if (presentResult == vk::Result::eErrorOutOfDateKHR || presentResult == vk::Result::eSuboptimalKHR) {
        _swapchainOutOfDate = true;
    }
}

void Renderer::createSyncObjects() {
    vk::SemaphoreCreateInfo semaphoreInfo;

    _imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
    for (auto& semaphore : _imageAvailableSemaphores) {
        semaphore = _device.createSemaphore(semaphoreInfo);
    }

    _renderFinishedSemaphores.resize(_swapchain->images().size());
    for (auto& semaphore : _renderFinishedSemaphores) {
        semaphore = _device.createSemaphore(semaphoreInfo);
    }
}

void Renderer::destroySyncObjects() {
    for (auto semaphore : _imageAvailableSemaphores) {
        if (semaphore) {
            _device.destroySemaphore(semaphore);
        }
    }
    _imageAvailableSemaphores.clear();

    for (auto semaphore : _renderFinishedSemaphores) {
        if (semaphore) {
            _device.destroySemaphore(semaphore);
        }
    }
    _renderFinishedSemaphores.clear();
}

void Renderer::drawQuad(glm::vec2 position, glm::vec2 size, f32 rotation, glm::vec4 color) {
    if (!_initialized || _currentFrameQuadCount >= MAX_QUADS_PER_FRAME) {
        return;
    }

    f32 c = std::cos(rotation);
    f32 s = std::sin(rotation);
    glm::vec2 half = size * 0.5f;
    glm::vec2 corners[4] = {
        {-half.x, -half.y},
        {half.x, -half.y},
        {half.x, half.y},
        {-half.x, half.y},
    };

    u32 firstVertex = _currentFrameQuadCount * 4;
    Vertex* vertices = static_cast<Vertex*>(_vertexBufferMapped[_currentFrameIndex]) + firstVertex;
    for (u32 i = 0; i < 4; ++i) {
        glm::vec2 rotated{corners[i].x * c - corners[i].y * s, corners[i].x * s + corners[i].y * c};
        vertices[i] = Vertex{position + rotated, color};
    }

    auto cmd = _frameResources.commandBuffer(_currentFrameIndex);
    cmd.draw(4, 1, firstVertex, 0);
    ++_currentFrameQuadCount;
}

bool Renderer::isValid() const {
    return _initialized;
}

VkRenderPass Renderer::renderPass() const {
    return static_cast<VkRenderPass>(_renderPass);
}

VkCommandBuffer Renderer::currentCommandBuffer() const {
    return _currentCommandBuffer;
}

Camera2D& Renderer::camera() {
    return _camera;
}

std::vector<char> Renderer::readFile(const std::string& filename) {
    std::ifstream file(filename, std::ios::ate | std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("failed to open file: " + filename);
    }

    size_t fileSize = static_cast<size_t>(file.tellg());
    std::vector<char> buffer(fileSize);
    file.seekg(0);
    file.read(buffer.data(), fileSize);
    file.close();

    return buffer;
}

vk::ShaderModule Renderer::createShaderModule(const std::vector<char>& code) {
    vk::ShaderModuleCreateInfo createInfo;
    createInfo.codeSize = code.size();
    createInfo.pCode = reinterpret_cast<const u32*>(code.data());
    return _device.createShaderModule(createInfo);
}

vk::RenderPass Renderer::buildRenderPass(vk::ImageLayout finalLayout) {
    vk::AttachmentDescription colorAttachment;
    colorAttachment.format = _swapchain->format();
    colorAttachment.samples = vk::SampleCountFlagBits::e1;
    colorAttachment.loadOp = vk::AttachmentLoadOp::eClear;
    colorAttachment.storeOp = vk::AttachmentStoreOp::eStore;
    colorAttachment.stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
    colorAttachment.stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
    colorAttachment.initialLayout = vk::ImageLayout::eUndefined;
    colorAttachment.finalLayout = finalLayout;

    vk::AttachmentReference colorAttachmentRef;
    colorAttachmentRef.attachment = 0;
    colorAttachmentRef.layout = vk::ImageLayout::eColorAttachmentOptimal;

    vk::SubpassDescription subpass;
    subpass.pipelineBindPoint = vk::PipelineBindPoint::eGraphics;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorAttachmentRef;

    vk::SubpassDependency dependency;
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput;
    dependency.srcAccessMask = {};
    dependency.dstStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput;
    dependency.dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite;

    vk::RenderPassCreateInfo renderPassInfo;
    renderPassInfo.attachmentCount = 1;
    renderPassInfo.pAttachments = &colorAttachment;
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpass;
    renderPassInfo.dependencyCount = 1;
    renderPassInfo.pDependencies = &dependency;

    return _device.createRenderPass(renderPassInfo);
}

void Renderer::createRenderPass() {
    _renderPass = buildRenderPass(vk::ImageLayout::ePresentSrcKHR);
}

void Renderer::createViewportRenderPass() {
    vk::AttachmentDescription colorAttachment;
    colorAttachment.format = _swapchain->format();
    colorAttachment.samples = vk::SampleCountFlagBits::e1;
    colorAttachment.loadOp = vk::AttachmentLoadOp::eClear;
    colorAttachment.storeOp = vk::AttachmentStoreOp::eStore;
    colorAttachment.stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
    colorAttachment.stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
    colorAttachment.initialLayout = vk::ImageLayout::eUndefined;
    colorAttachment.finalLayout = vk::ImageLayout::eColorAttachmentOptimal;

    vk::AttachmentDescription depthAttachment;
    depthAttachment.format = vk::Format::eD32Sfloat;
    depthAttachment.samples = vk::SampleCountFlagBits::e1;
    depthAttachment.loadOp = vk::AttachmentLoadOp::eClear;
    depthAttachment.storeOp = vk::AttachmentStoreOp::eDontCare;
    depthAttachment.stencilLoadOp = vk::AttachmentLoadOp::eDontCare;
    depthAttachment.stencilStoreOp = vk::AttachmentStoreOp::eDontCare;
    depthAttachment.initialLayout = vk::ImageLayout::eUndefined;
    depthAttachment.finalLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal;

    vk::AttachmentReference colorRef;
    colorRef.attachment = 0;
    colorRef.layout = vk::ImageLayout::eColorAttachmentOptimal;

    vk::AttachmentReference depthRef;
    depthRef.attachment = 1;
    depthRef.layout = vk::ImageLayout::eDepthStencilAttachmentOptimal;

    vk::SubpassDescription subpass;
    subpass.pipelineBindPoint = vk::PipelineBindPoint::eGraphics;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorRef;
    subpass.pDepthStencilAttachment = &depthRef;

    vk::SubpassDependency dependency;
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput | vk::PipelineStageFlagBits::eEarlyFragmentTests;
    dependency.srcAccessMask = {};
    dependency.dstStageMask = vk::PipelineStageFlagBits::eColorAttachmentOutput | vk::PipelineStageFlagBits::eEarlyFragmentTests;
    dependency.dstAccessMask = vk::AccessFlagBits::eColorAttachmentWrite | vk::AccessFlagBits::eDepthStencilAttachmentWrite;

    std::array<vk::AttachmentDescription, 2> attachments = {colorAttachment, depthAttachment};
    vk::RenderPassCreateInfo renderPassInfo;
    renderPassInfo.attachmentCount = static_cast<u32>(attachments.size());
    renderPassInfo.pAttachments = attachments.data();
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpass;
    renderPassInfo.dependencyCount = 1;
    renderPassInfo.pDependencies = &dependency;

    _viewportRenderPass = _device.createRenderPass(renderPassInfo);
}

void Renderer::createDescriptorSetLayout() {
    vk::DescriptorSetLayoutBinding uboLayoutBinding;
    uboLayoutBinding.binding = 0;
    uboLayoutBinding.descriptorType = vk::DescriptorType::eUniformBuffer;
    uboLayoutBinding.descriptorCount = 1;
    uboLayoutBinding.stageFlags = vk::ShaderStageFlagBits::eVertex;
    uboLayoutBinding.pImmutableSamplers = nullptr;

    vk::DescriptorSetLayoutCreateInfo layoutInfo;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings = &uboLayoutBinding;

    _descriptorSetLayout = _device.createDescriptorSetLayout(layoutInfo);
}

void Renderer::createGraphicsPipeline() {
    auto vertCode = readFile("shaders/quad.vert.spv");
    auto fragCode = readFile("shaders/quad.frag.spv");

    vk::ShaderModule vertShaderModule = createShaderModule(vertCode);
    vk::ShaderModule fragShaderModule = createShaderModule(fragCode);

    vk::PipelineShaderStageCreateInfo vertShaderStageInfo;
    vertShaderStageInfo.stage = vk::ShaderStageFlagBits::eVertex;
    vertShaderStageInfo.module = vertShaderModule;
    vertShaderStageInfo.pName = "main";

    vk::PipelineShaderStageCreateInfo fragShaderStageInfo;
    fragShaderStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
    fragShaderStageInfo.module = fragShaderModule;
    fragShaderStageInfo.pName = "main";

    vk::PipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};

    vk::VertexInputBindingDescription bindingDescription;
    bindingDescription.binding = 0;
    bindingDescription.stride = sizeof(Vertex);
    bindingDescription.inputRate = vk::VertexInputRate::eVertex;

    vk::VertexInputAttributeDescription attributeDescriptions[2];
    attributeDescriptions[0].binding = 0;
    attributeDescriptions[0].location = 0;
    attributeDescriptions[0].format = vk::Format::eR32G32Sfloat;
    attributeDescriptions[0].offset = offsetof(Vertex, position);
    attributeDescriptions[1].binding = 0;
    attributeDescriptions[1].location = 1;
    attributeDescriptions[1].format = vk::Format::eR32G32B32A32Sfloat;
    attributeDescriptions[1].offset = offsetof(Vertex, color);

    vk::PipelineVertexInputStateCreateInfo vertexInputInfo;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
    vertexInputInfo.vertexAttributeDescriptionCount = 2;
    vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions;

    vk::PipelineInputAssemblyStateCreateInfo inputAssembly;
    inputAssembly.topology = vk::PrimitiveTopology::eTriangleStrip;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    vk::Viewport viewport;
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<f32>(_swapchain->extent().width);
    viewport.height = static_cast<f32>(_swapchain->extent().height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    vk::Rect2D scissor;
    scissor.offset = vk::Offset2D{0, 0};
    scissor.extent = _swapchain->extent();

    vk::PipelineViewportStateCreateInfo viewportState;
    viewportState.viewportCount = 1;
    viewportState.pViewports = &viewport;
    viewportState.scissorCount = 1;
    viewportState.pScissors = &scissor;

    vk::PipelineRasterizationStateCreateInfo rasterizer;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = vk::PolygonMode::eFill;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = vk::CullModeFlagBits::eNone;
    rasterizer.frontFace = vk::FrontFace::eClockwise;
    rasterizer.depthBiasEnable = VK_FALSE;

    vk::PipelineMultisampleStateCreateInfo multisampling;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = vk::SampleCountFlagBits::e1;

    vk::PipelineColorBlendAttachmentState colorBlendAttachment;
    colorBlendAttachment.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
    colorBlendAttachment.blendEnable = VK_TRUE;
    colorBlendAttachment.srcColorBlendFactor = vk::BlendFactor::eSrcAlpha;
    colorBlendAttachment.dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha;
    colorBlendAttachment.colorBlendOp = vk::BlendOp::eAdd;
    colorBlendAttachment.srcAlphaBlendFactor = vk::BlendFactor::eOne;
    colorBlendAttachment.dstAlphaBlendFactor = vk::BlendFactor::eZero;
    colorBlendAttachment.alphaBlendOp = vk::BlendOp::eAdd;

    vk::PipelineColorBlendStateCreateInfo colorBlending;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.logicOp = vk::LogicOp::eCopy;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;
    colorBlending.blendConstants[0] = 0.0f;
    colorBlending.blendConstants[1] = 0.0f;
    colorBlending.blendConstants[2] = 0.0f;
    colorBlending.blendConstants[3] = 0.0f;

    vk::PipelineLayoutCreateInfo pipelineLayoutInfo;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &_descriptorSetLayout;

    _pipelineLayout = _device.createPipelineLayout(pipelineLayoutInfo);

    vk::GraphicsPipelineCreateInfo pipelineInfo;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.layout = _pipelineLayout;
    pipelineInfo.renderPass = _renderPass;
    pipelineInfo.subpass = 0;
    pipelineInfo.basePipelineHandle = nullptr;

    auto pipelineResult = _device.createGraphicsPipeline(nullptr, pipelineInfo);
    if (pipelineResult.result != vk::Result::eSuccess) {
        throw std::runtime_error("failed to create graphics pipeline");
    }
    _pipeline = pipelineResult.value;

    _device.destroyShaderModule(vertShaderModule);
    _device.destroyShaderModule(fragShaderModule);
}

void Renderer::createViewportPipeline() {
    auto vertCode = readFile("shaders/cube.vert.spv");
    auto fragCode = readFile("shaders/cube.frag.spv");

    vk::ShaderModule vertShaderModule = createShaderModule(vertCode);
    vk::ShaderModule fragShaderModule = createShaderModule(fragCode);

    vk::PipelineShaderStageCreateInfo vertShaderStageInfo;
    vertShaderStageInfo.stage = vk::ShaderStageFlagBits::eVertex;
    vertShaderStageInfo.module = vertShaderModule;
    vertShaderStageInfo.pName = "main";

    vk::PipelineShaderStageCreateInfo fragShaderStageInfo;
    fragShaderStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
    fragShaderStageInfo.module = fragShaderModule;
    fragShaderStageInfo.pName = "main";

    vk::PipelineShaderStageCreateInfo shaderStages[] = {vertShaderStageInfo, fragShaderStageInfo};

    vk::VertexInputBindingDescription bindingDescription;
    bindingDescription.binding = 0;
    bindingDescription.stride = sizeof(Vertex3D);
    bindingDescription.inputRate = vk::VertexInputRate::eVertex;

    vk::VertexInputAttributeDescription attributeDescriptions[2];
    attributeDescriptions[0].binding = 0;
    attributeDescriptions[0].location = 0;
    attributeDescriptions[0].format = vk::Format::eR32G32B32Sfloat;
    attributeDescriptions[0].offset = offsetof(Vertex3D, position);
    attributeDescriptions[1].binding = 0;
    attributeDescriptions[1].location = 1;
    attributeDescriptions[1].format = vk::Format::eR32G32B32A32Sfloat;
    attributeDescriptions[1].offset = offsetof(Vertex3D, color);

    vk::PipelineVertexInputStateCreateInfo vertexInputInfo;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
    vertexInputInfo.vertexAttributeDescriptionCount = 2;
    vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions;

    vk::PipelineInputAssemblyStateCreateInfo inputAssembly;
    inputAssembly.topology = vk::PrimitiveTopology::eTriangleList;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    vk::Viewport viewport;
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<f32>(_viewportExtent.width);
    viewport.height = static_cast<f32>(_viewportExtent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    vk::Rect2D scissor;
    scissor.offset = vk::Offset2D{0, 0};
    scissor.extent = vk::Extent2D{_viewportExtent.width, _viewportExtent.height};

    vk::PipelineViewportStateCreateInfo viewportState;
    viewportState.viewportCount = 1;
    viewportState.pViewports = &viewport;
    viewportState.scissorCount = 1;
    viewportState.pScissors = &scissor;

    vk::PipelineRasterizationStateCreateInfo rasterizer;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = vk::PolygonMode::eFill;
    rasterizer.lineWidth = 1.0f;
    rasterizer.cullMode = vk::CullModeFlagBits::eBack;
    rasterizer.frontFace = vk::FrontFace::eCounterClockwise;
    rasterizer.depthBiasEnable = VK_FALSE;

    vk::PipelineMultisampleStateCreateInfo multisampling;
    multisampling.sampleShadingEnable = VK_FALSE;
    multisampling.rasterizationSamples = vk::SampleCountFlagBits::e1;

    vk::PipelineDepthStencilStateCreateInfo depthStencil;
    depthStencil.depthTestEnable = VK_TRUE;
    depthStencil.depthWriteEnable = VK_TRUE;
    depthStencil.depthCompareOp = vk::CompareOp::eLess;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    vk::PipelineColorBlendAttachmentState colorBlendAttachment;
    colorBlendAttachment.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
    colorBlendAttachment.blendEnable = VK_FALSE;

    vk::PipelineColorBlendStateCreateInfo colorBlending;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;

    vk::PipelineLayoutCreateInfo pipelineLayoutInfo;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &_descriptorSetLayout;

    _viewportPipelineLayout = _device.createPipelineLayout(pipelineLayoutInfo);

    vk::GraphicsPipelineCreateInfo pipelineInfo;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.layout = _viewportPipelineLayout;
    pipelineInfo.renderPass = _viewportRenderPass;
    pipelineInfo.subpass = 0;

    auto pipelineResult = _device.createGraphicsPipeline(nullptr, pipelineInfo);
    if (pipelineResult.result != vk::Result::eSuccess) {
        throw std::runtime_error("failed to create viewport pipeline");
    }
    _viewportPipeline = pipelineResult.value;

    _device.destroyShaderModule(vertShaderModule);
    _device.destroyShaderModule(fragShaderModule);
}

void Renderer::createFramebuffers() {
    auto& imageViews = _swapchain->imageViews();
    _framebuffers.resize(imageViews.size());
    for (size_t i = 0; i < imageViews.size(); ++i) {
        vk::ImageView attachments[] = {imageViews[i]};
        vk::FramebufferCreateInfo framebufferInfo;
        framebufferInfo.renderPass = _renderPass;
        framebufferInfo.attachmentCount = 1;
        framebufferInfo.pAttachments = attachments;
        framebufferInfo.width = _swapchain->extent().width;
        framebufferInfo.height = _swapchain->extent().height;
        framebufferInfo.layers = 1;
        _framebuffers[i] = _device.createFramebuffer(framebufferInfo);
    }
}

void Renderer::createViewportFramebuffer(VkDevice device, VkImageView imageView, VkExtent2D extent) {
    if (_viewportDepthImageView) {
        vkDestroyImageView(device, _viewportDepthImageView, nullptr);
        _viewportDepthImageView = VK_NULL_HANDLE;
    }
    if (_viewportDepthImage != VK_NULL_HANDLE) {
        _vmaManager->destroyImage(_viewportDepthImage, _viewportDepthAllocation);
        _viewportDepthImage = VK_NULL_HANDLE;
        _viewportDepthAllocation = VK_NULL_HANDLE;
    }

    VkImageCreateInfo depthInfo{};
    depthInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    depthInfo.imageType = VK_IMAGE_TYPE_2D;
    depthInfo.format = VK_FORMAT_D32_SFLOAT;
    depthInfo.extent = {extent.width, extent.height, 1};
    depthInfo.mipLevels = 1;
    depthInfo.arrayLayers = 1;
    depthInfo.samples = VK_SAMPLE_COUNT_1_BIT;
    depthInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
    depthInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
    depthInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    depthInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    auto alloc = _vmaManager->createImage(depthInfo, VMA_MEMORY_USAGE_GPU_ONLY);
    _viewportDepthImage = alloc.image;
    _viewportDepthAllocation = alloc.allocation;

    VkImageViewCreateInfo viewInfo{};
    viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    viewInfo.image = _viewportDepthImage;
    viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
    viewInfo.format = VK_FORMAT_D32_SFLOAT;
    viewInfo.subresourceRange = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1};

    if (vkCreateImageView(device, &viewInfo, nullptr, &_viewportDepthImageView) != VK_SUCCESS) {
        throw std::runtime_error("failed to create viewport depth image view");
    }

    VkImageView attachments[] = {imageView, _viewportDepthImageView};
    VkFramebufferCreateInfo framebufferInfo{};
    framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebufferInfo.renderPass = static_cast<VkRenderPass>(_viewportRenderPass);
    framebufferInfo.attachmentCount = 2;
    framebufferInfo.pAttachments = attachments;
    framebufferInfo.width = extent.width;
    framebufferInfo.height = extent.height;
    framebufferInfo.layers = 1;

    if (vkCreateFramebuffer(device, &framebufferInfo, nullptr, &_viewportFramebuffer) != VK_SUCCESS) {
        throw std::runtime_error("failed to create viewport framebuffer");
    }

    _viewportImageView = imageView;
    _viewportExtent = extent;

    if (_viewportPipeline == nullptr) {
        createViewportPipeline();
    }
}

void Renderer::renderCubesToViewport(VkCommandBuffer cmd, VkFramebuffer framebuffer, VkExtent2D extent, VkImage image, const BackendTransformOutput* transforms, u32 count) {
    VkCommandBuffer vkCmd = cmd;

    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

    vkCmdPipelineBarrier(vkCmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

    _viewportCamera.setPerspective(45.0f, extent.width > 0 ? (float)extent.width / (float)extent.height : 1.0f, 0.1f, 100.0f);
    _viewportCamera.setPosition(glm::vec3(0.0f, 0.0f, 8.0f));
    _viewportCamera.setTarget(glm::vec3(0.0f, 0.0f, 0.0f));

    glm::mat4 viewProjection = _viewportCamera.viewProjection();
    std::memcpy(_viewportUniformBufferMapped, &viewProjection, sizeof(viewProjection));

    u32 cubeCount = count > MAX_QUADS_PER_FRAME ? MAX_QUADS_PER_FRAME : count;
    Vertex3D* vertices = static_cast<Vertex3D*>(_viewportVertexBufferMapped);
    for (u32 i = 0; i < cubeCount; ++i) {
        const auto& t = transforms[i];
        glm::vec3 c(t.position_x, t.position_y, t.position_z);
        float h = 0.5f;
        glm::vec3 p[8] = {
            c + glm::vec3(-h, -h, -h), c + glm::vec3( h, -h, -h),
            c + glm::vec3( h,  h, -h), c + glm::vec3(-h,  h, -h),
            c + glm::vec3(-h, -h,  h), c + glm::vec3( h, -h,  h),
            c + glm::vec3( h,  h,  h), c + glm::vec3(-h,  h,  h)
        };
        glm::vec4 col(1.0f);
        u32 idx[36] = {
            0,1,2, 2,3,0,
            4,5,6, 6,7,4,
            0,4,7, 7,3,0,
            1,5,6, 6,2,1,
            3,7,6, 6,2,3,
            0,4,5, 5,1,0
        };
        for (u32 j = 0; j < 36; ++j) {
            vertices[i * 36 + j] = Vertex3D{p[idx[j]], col};
        }
    }

    vk::ClearValue clearValues[2];
    clearValues[0].color = vk::ClearColorValue(std::array<float,4>{0.1f,0.1f,0.15f,1.0f});
    clearValues[1].depthStencil = vk::ClearDepthStencilValue(1.0f, 0);

    vk::RenderPassBeginInfo renderPassInfo;
    renderPassInfo.renderPass = _viewportRenderPass;
    renderPassInfo.framebuffer = vk::Framebuffer(framebuffer);
    renderPassInfo.renderArea.offset = vk::Offset2D{0, 0};
    renderPassInfo.renderArea.extent = vk::Extent2D{extent.width, extent.height};
    renderPassInfo.clearValueCount = 2;
    renderPassInfo.pClearValues = clearValues;

    auto vkcmd = vk::CommandBuffer(vkCmd);
    vkcmd.beginRenderPass(renderPassInfo, vk::SubpassContents::eInline);
    vkcmd.bindPipeline(vk::PipelineBindPoint::eGraphics, _viewportPipeline);
    vkcmd.bindVertexBuffers(0, _viewportVertexBuffer.buffer, vk::DeviceSize{0});
    vkcmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, _viewportPipelineLayout, 0, 1, &_viewportDescriptorSet, 0, nullptr);

    for (u32 i = 0; i < cubeCount; ++i) {
        vkcmd.draw(36, 1, i * 36, 0);
    }

    _vmaManager->flushAllocation(_viewportUniformBuffer.allocation);
    _vmaManager->flushAllocation(_viewportVertexBuffer.allocation);

    vkcmd.endRenderPass();

    barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    vkCmdPipelineBarrier(vkCmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

void Renderer::createVertexBuffers() {
    VkDeviceSize bufferSize = sizeof(Vertex3D) * 36 * MAX_QUADS_PER_FRAME;

    _vertexBuffers.resize(MAX_FRAMES_IN_FLIGHT);
    _vertexBufferMapped.resize(MAX_FRAMES_IN_FLIGHT);

    for (u32 i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
        auto alloc = _vmaManager->createBuffer(bufferSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU);
        _vertexBuffers[i].buffer = alloc.buffer;
        _vertexBuffers[i].allocation = alloc.allocation;
        _vertexBufferMapped[i] = _vmaManager->mapMemory(alloc.allocation);
    }

    auto viewportAlloc = _vmaManager->createBuffer(bufferSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VMA_MEMORY_USAGE_CPU_TO_GPU);
    _viewportVertexBuffer.buffer = viewportAlloc.buffer;
    _viewportVertexBuffer.allocation = viewportAlloc.allocation;
    _viewportVertexBufferMapped = _vmaManager->mapMemory(viewportAlloc.allocation);
}

void Renderer::createUniformBuffers() {
    auto imageCount = _swapchain->imageViews().size();
    VkDeviceSize bufferSize = sizeof(UniformBufferObject);

    _uniformBuffers.resize(imageCount);
    _uniformBufferMapped.resize(imageCount);

    for (size_t i = 0; i < imageCount; ++i) {
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = bufferSize;
        bufferInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        auto alloc = _vmaManager->createBuffer(bufferInfo.size, bufferInfo.usage, VMA_MEMORY_USAGE_CPU_TO_GPU);
        _uniformBuffers[i].buffer = alloc.buffer;
        _uniformBuffers[i].allocation = alloc.allocation;

        _uniformBufferMapped[i] = _vmaManager->mapMemory(alloc.allocation);
    }

    VkBufferCreateInfo viewportBufferInfo{};
    viewportBufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    viewportBufferInfo.size = bufferSize;
    viewportBufferInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
    viewportBufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    auto viewportAlloc = _vmaManager->createBuffer(viewportBufferInfo.size, viewportBufferInfo.usage, VMA_MEMORY_USAGE_CPU_TO_GPU);
    _viewportUniformBuffer.buffer = viewportAlloc.buffer;
    _viewportUniformBuffer.allocation = viewportAlloc.allocation;
    _viewportUniformBufferMapped = _vmaManager->mapMemory(viewportAlloc.allocation);
}

void Renderer::createDescriptorPool() {
    auto imageCount = static_cast<u32>(_swapchain->imageViews().size());
    vk::DescriptorPoolSize poolSize;
    poolSize.type = vk::DescriptorType::eUniformBuffer;
    poolSize.descriptorCount = imageCount + 1;

    vk::DescriptorPoolCreateInfo poolInfo;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    poolInfo.maxSets = imageCount + 1;

    _descriptorPool = _device.createDescriptorPool(poolInfo);
}

void Renderer::createDescriptorSets() {
    auto imageCount = _swapchain->imageViews().size();
    std::vector<vk::DescriptorSetLayout> layouts(imageCount + 1, _descriptorSetLayout);
    vk::DescriptorSetAllocateInfo allocInfo;
    allocInfo.descriptorPool = _descriptorPool;
    allocInfo.descriptorSetCount = static_cast<u32>(imageCount + 1);
    allocInfo.pSetLayouts = layouts.data();
    auto sets = _device.allocateDescriptorSets(allocInfo);

    _descriptorSets.assign(sets.begin(), sets.begin() + imageCount);
    _viewportDescriptorSet = sets.back();

    for (size_t i = 0; i < imageCount; ++i) {
        vk::DescriptorBufferInfo bufferInfo;
        bufferInfo.buffer = _uniformBuffers[i].buffer;
        bufferInfo.offset = 0;
        bufferInfo.range = sizeof(UniformBufferObject);

        vk::WriteDescriptorSet descriptorWrite;
        descriptorWrite.dstSet = _descriptorSets[i];
        descriptorWrite.dstBinding = 0;
        descriptorWrite.dstArrayElement = 0;
        descriptorWrite.descriptorType = vk::DescriptorType::eUniformBuffer;
        descriptorWrite.descriptorCount = 1;
        descriptorWrite.pBufferInfo = &bufferInfo;

        _device.updateDescriptorSets(1, &descriptorWrite, 0, nullptr);
    }

    vk::DescriptorBufferInfo viewportBufferInfo;
    viewportBufferInfo.buffer = _viewportUniformBuffer.buffer;
    viewportBufferInfo.offset = 0;
    viewportBufferInfo.range = sizeof(UniformBufferObject);

    vk::WriteDescriptorSet viewportWrite;
    viewportWrite.dstSet = _viewportDescriptorSet;
    viewportWrite.dstBinding = 0;
    viewportWrite.dstArrayElement = 0;
    viewportWrite.descriptorType = vk::DescriptorType::eUniformBuffer;
    viewportWrite.descriptorCount = 1;
    viewportWrite.pBufferInfo = &viewportBufferInfo;

    _device.updateDescriptorSets(1, &viewportWrite, 0, nullptr);
}
