#pragma once

#include "mew/core/Types.h"
#include "mew/vulkan/VkContext.h"
#include "mew/vulkan/Swapchain.h"
#include "mew/vulkan/CommandPool.h"
#include "mew/vulkan/FrameResources.h"
#include "mew/render/Camera2D.h"
#include "mew/render/Camera3D.h"
#include "mew/backend/backend.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <vulkan/vulkan.hpp>
#include <vector>

#include "vma_wrapper.h"

struct Vertex {
    glm::vec2 position;
    glm::vec4 color;
};

struct Vertex3D {
    glm::vec3 position;
    glm::vec4 color;
};

struct UniformBufferObject {
    glm::mat4 mvp;
};

class Renderer {
public:
    static constexpr u32 MAX_FRAMES_IN_FLIGHT = 2;
    static constexpr u32 MAX_QUADS_PER_FRAME = 4096;

    Renderer();
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    void init(VmaManager& vmaManager, VkContext& context, Swapchain& swapchain, CommandPool& commandPool);
    void cleanup();
    void recreateSwapchain(u32 width, u32 height);
    bool swapchainOutOfDate() const;

    u32 beginFrame();
    void endFrame();
    void drawQuad(glm::vec2 position, glm::vec2 size, f32 rotation, glm::vec4 color);
    bool isValid() const;

    VkRenderPass renderPass() const;
    VkCommandBuffer currentCommandBuffer() const;
    VkFramebuffer viewportFramebuffer() const { return _viewportFramebuffer; }
    void renderCubesToViewport(VkCommandBuffer cmd, VkFramebuffer framebuffer, VkExtent2D extent, VkImage image, const BackendTransformOutput* transforms, u32 count);
    void createViewportFramebuffer(VkDevice device, VkImageView imageView, VkExtent2D extent);

    Camera2D& camera();
    Camera3D& viewportCamera();

private:
    std::vector<char> readFile(const std::string& filename);
    vk::ShaderModule createShaderModule(const std::vector<char>& code);

    vk::RenderPass buildRenderPass(vk::ImageLayout finalLayout);
    void createRenderPass();
    void createViewportRenderPass();
    void createDescriptorSetLayout();
    void createGraphicsPipeline();
    void createViewportPipeline();
    void createFramebuffers();
    void createVertexBuffers();
    void createUniformBuffers();
    void createDescriptorPool();
    void createDescriptorSets();
    void createSyncObjects();
    void destroySyncObjects();

    VmaManager* _vmaManager;
    VkContext* _context;
    Swapchain* _swapchain;
    CommandPool* _commandPool;
    vk::Device _device;
    FrameResources _frameResources;
    std::vector<vk::Semaphore> _imageAvailableSemaphores;
    std::vector<vk::Semaphore> _renderFinishedSemaphores;

    vk::RenderPass _renderPass;
    vk::RenderPass _viewportRenderPass;
    vk::Pipeline _viewportPipeline;
    vk::PipelineLayout _viewportPipelineLayout;
    vk::PipelineLayout _pipelineLayout;
    vk::Pipeline _pipeline;
    std::vector<vk::Framebuffer> _framebuffers;
    VkFramebuffer _viewportFramebuffer;
    VkImageView _viewportImageView;
    vk::Extent2D _viewportExtent;
    VkImage _viewportDepthImage;
    VkImageView _viewportDepthImageView;
    VmaAllocation _viewportDepthAllocation;
    vk::DescriptorSetLayout _descriptorSetLayout;
    vk::DescriptorPool _descriptorPool;
    std::vector<vk::DescriptorSet> _descriptorSets;

    struct BufferAlloc {
        vk::Buffer buffer;
        VmaAllocation allocation;
    };

    std::vector<BufferAlloc> _vertexBuffers;
    std::vector<void*> _vertexBufferMapped;
    BufferAlloc _viewportVertexBuffer;
    void* _viewportVertexBufferMapped;

    std::vector<BufferAlloc> _uniformBuffers;
    std::vector<void*> _uniformBufferMapped;
    BufferAlloc _viewportUniformBuffer;
    void* _viewportUniformBufferMapped;
    vk::DescriptorSet _viewportDescriptorSet;

    u32 _currentFrameQuadCount;
    u32 _currentFrameIndex;
    u32 _currentImageIndex;
    VkCommandBuffer _currentCommandBuffer;
    Camera2D _camera;
    Camera3D _viewportCamera;
    bool _initialized;
    bool _swapchainOutOfDate;
    std::vector<vk::RenderPass> _retiredRenderPasses;
};
