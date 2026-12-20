#include "mew/render/Renderer.h"
#include "mew/core/Logger.h"

#include <vulkan/vulkan.h>
#include <cstring>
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
    , _viewportExtent{0, 0}
    , _vertexBufferAllocation(VK_NULL_HANDLE)
    , _vertexBufferMapped(nullptr)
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
    createVertexBuffer();
    createUniformBuffers();
    createDescriptorPool();
    createDescriptorSets();

    _frameResources.init(_device, _commandPool->handle());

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

    _device.destroyPipeline(_pipeline);
    _device.destroyPipelineLayout(_pipelineLayout);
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

    _vmaManager->unmapMemory(_vertexBufferAllocation);
    _vertexBufferMapped = nullptr;
    _vmaManager->destroyBuffer(_vertexBuffer, _vertexBufferAllocation);
    _vertexBuffer = VK_NULL_HANDLE;
    _vertexBufferAllocation = VK_NULL_HANDLE;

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

    for (size_t i = 0; i < _uniformBuffers.size(); ++i) {
        _vmaManager->unmapMemory(_uniformBuffers[i].allocation);
        _vmaManager->destroyBuffer(_uniformBuffers[i].buffer, _uniformBuffers[i].allocation);
    }
    _uniformBuffers.clear();
    _uniformBufferMapped.clear();

    _device.destroyDescriptorPool(_descriptorPool);
    _descriptorPool = nullptr;
    _descriptorSets.clear();

    vk::Format oldFormat = _swapchain->format();
    _swapchain->recreate(static_cast<i32>(width), static_cast<i32>(height));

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
    }

    _currentImageIndex = 0;
    _swapchainOutOfDate = false;
}

bool Renderer::swapchainOutOfDate() const {
    return _swapchainOutOfDate;
}

u32 Renderer::beginFrame() {
    auto waitResult = _device.waitForFences({_frameResources.inFlightFence()}, VK_TRUE, ~0ULL);
    if (waitResult != vk::Result::eSuccess && waitResult != vk::Result::eTimeout) {
        throw std::runtime_error("failed to wait for fence");
    }
    _device.resetFences({_frameResources.inFlightFence()});

    u32 imageIndex = 0;
    auto result = _device.acquireNextImageKHR(_swapchain->handle(), ~0ULL, _frameResources.imageAvailableSemaphore(), nullptr, &imageIndex);
    if (result == vk::Result::eErrorOutOfDateKHR) {
        _swapchainOutOfDate = true;
        return 0;
    }
    if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
        throw std::runtime_error("failed to acquire swapchain image");
    }

    _currentImageIndex = imageIndex;

    auto cmd = _frameResources.commandBuffer();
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
    cmd.bindVertexBuffers(0, _vertexBuffer, vk::DeviceSize{0});

    return imageIndex;
}

void Renderer::endFrame() {
    auto cmd = _frameResources.commandBuffer();
    cmd.endRenderPass();
    cmd.end();

    vk::Semaphore imageAvailable = _frameResources.imageAvailableSemaphore();
    vk::Semaphore renderFinished = _frameResources.renderFinishedSemaphore();

    vk::PipelineStageFlags waitStages[] = {vk::PipelineStageFlagBits::eColorAttachmentOutput};
    vk::SubmitInfo submitInfo;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = &imageAvailable;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &cmd;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &renderFinished;

    _context->graphicsQueue().submit({submitInfo}, _frameResources.inFlightFence());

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

void Renderer::drawQuad(glm::vec2 position, glm::vec2 size, f32 rotation, glm::vec4 color) {
    glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(position, 0.0f));
    model = glm::rotate(model, rotation, glm::vec3(0.0f, 0.0f, 1.0f));
    model = glm::scale(model, glm::vec3(size, 1.0f));

    glm::mat4 mvp = _camera.viewProjection() * model;
    std::memcpy(_uniformBufferMapped[_currentImageIndex], &mvp, sizeof(mvp));

    Vertex vertices[4] = {
        {glm::vec2(-0.5f, -0.5f), color},
        {glm::vec2(0.5f, -0.5f), color},
        {glm::vec2(0.5f, 0.5f), color},
        {glm::vec2(-0.5f, 0.5f), color},
    };
    for (auto& v : vertices) {
        v.position = glm::vec2(model * glm::vec4(v.position, 0.0f, 1.0f));
    }

    std::memcpy(_vertexBufferMapped, vertices, sizeof(vertices));

    auto cmd = _frameResources.commandBuffer();
    cmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, _pipelineLayout, 0, 1, &_descriptorSets[_currentImageIndex], 0, nullptr);
    cmd.bindVertexBuffers(0, _vertexBuffer, vk::DeviceSize{0});
    cmd.draw(4, 1, 0, 0);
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
    _viewportRenderPass = buildRenderPass(vk::ImageLayout::eColorAttachmentOptimal);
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
    VkImageView attachments[] = {imageView};
    VkFramebufferCreateInfo framebufferInfo{};
    framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebufferInfo.renderPass = static_cast<VkRenderPass>(_viewportRenderPass);
    framebufferInfo.attachmentCount = 1;
    framebufferInfo.pAttachments = attachments;
    framebufferInfo.width = extent.width;
    framebufferInfo.height = extent.height;
    framebufferInfo.layers = 1;

    if (vkCreateFramebuffer(device, &framebufferInfo, nullptr, &_viewportFramebuffer) != VK_SUCCESS) {
        throw std::runtime_error("failed to create viewport framebuffer");
    }

    _viewportImageView = imageView;
    _viewportExtent = extent;
}

void Renderer::renderQuadsToViewport(VkCommandBuffer cmd, VkFramebuffer framebuffer, VkExtent2D extent, VkImage image, const BackendTransformOutput* transforms, u32 count) {
    VkCommandBuffer vkCmd = cmd;

    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

    vkCmdPipelineBarrier(vkCmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

    vk::RenderPassBeginInfo renderPassInfo;
    renderPassInfo.renderPass = _viewportRenderPass;
    renderPassInfo.framebuffer = vk::Framebuffer(framebuffer);
    renderPassInfo.renderArea.offset = vk::Offset2D{0, 0};
    renderPassInfo.renderArea.extent = vk::Extent2D{extent.width, extent.height};
    std::array<float, 4> clearColor = {0.1f, 0.1f, 0.15f, 1.0f};
    vk::ClearValue clearValue;
    clearValue.color = vk::ClearColorValue(clearColor);
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearValue;

    auto vkcmd = vk::CommandBuffer(vkCmd);
    vkcmd.beginRenderPass(renderPassInfo, vk::SubpassContents::eInline);
    vkcmd.bindPipeline(vk::PipelineBindPoint::eGraphics, _pipeline);
    vkcmd.bindVertexBuffers(0, _vertexBuffer, vk::DeviceSize{0});

    for (u32 i = 0; i < count; ++i) {
        const auto& t = transforms[i];
        glm::mat4 model = glm::translate(glm::mat4(1.0f), glm::vec3(t.position_x, t.position_y, t.position_z));
        model = glm::scale(model, glm::vec3(16.0f, 16.0f, 1.0f));

        glm::mat4 mvp = _camera.viewProjection() * model;
        std::memcpy(_uniformBufferMapped[_currentImageIndex], &mvp, sizeof(mvp));

        vkcmd.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, _pipelineLayout, 0, 1, &_descriptorSets[_currentImageIndex], 0, nullptr);
        vkcmd.draw(4, 1, 0, 0);
    }

    vkcmd.endRenderPass();

    barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    vkCmdPipelineBarrier(vkCmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

void Renderer::createVertexBuffer() {
    vk::DeviceSize bufferSize = sizeof(Vertex) * 4;

    VkBufferCreateInfo bufferInfo{};
    bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bufferInfo.size = static_cast<VkDeviceSize>(bufferSize);
    bufferInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    auto alloc = _vmaManager->createBuffer(bufferInfo.size, bufferInfo.usage, VMA_MEMORY_USAGE_CPU_TO_GPU);
    _vertexBuffer = alloc.buffer;
    _vertexBufferAllocation = alloc.allocation;

    _vertexBufferMapped = _vmaManager->mapMemory(_vertexBufferAllocation);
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
}

void Renderer::createDescriptorPool() {
    auto imageCount = static_cast<u32>(_swapchain->imageViews().size());
    vk::DescriptorPoolSize poolSize;
    poolSize.type = vk::DescriptorType::eUniformBuffer;
    poolSize.descriptorCount = imageCount;

    vk::DescriptorPoolCreateInfo poolInfo;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    poolInfo.maxSets = imageCount;

    _descriptorPool = _device.createDescriptorPool(poolInfo);
}

void Renderer::createDescriptorSets() {
    auto imageCount = _swapchain->imageViews().size();
    std::vector<vk::DescriptorSetLayout> layouts(imageCount, _descriptorSetLayout);
    vk::DescriptorSetAllocateInfo allocInfo;
    allocInfo.descriptorPool = _descriptorPool;
    allocInfo.descriptorSetCount = static_cast<u32>(imageCount);
    allocInfo.pSetLayouts = layouts.data();
    _descriptorSets = _device.allocateDescriptorSets(allocInfo);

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
}
