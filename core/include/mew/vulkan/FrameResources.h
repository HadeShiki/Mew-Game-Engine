#pragma once

#include <vulkan/vulkan.hpp>

class FrameResources {
public:
    FrameResources();
    ~FrameResources();

    FrameResources(const FrameResources&) = delete;
    FrameResources& operator=(const FrameResources&) = delete;

    void init(vk::Device device, vk::CommandPool commandPool);
    void cleanup();

    vk::Semaphore imageAvailableSemaphore() const;
    vk::Semaphore renderFinishedSemaphore() const;
    vk::Fence inFlightFence() const;
    vk::CommandBuffer commandBuffer() const;

private:
    vk::Device _device;
    vk::Semaphore _imageAvailableSemaphore;
    vk::Semaphore _renderFinishedSemaphore;
    vk::Fence _inFlightFence;
    vk::CommandBuffer _commandBuffer;
};
