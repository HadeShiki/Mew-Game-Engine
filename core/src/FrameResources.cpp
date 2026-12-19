#include "mew/vulkan/FrameResources.h"

FrameResources::FrameResources() {}

FrameResources::~FrameResources() {
    cleanup();
}

void FrameResources::init(vk::Device device, vk::CommandPool commandPool) {
    _device = std::move(device);

    vk::SemaphoreCreateInfo semaphoreInfo;
    _imageAvailableSemaphore = _device.createSemaphore(semaphoreInfo);
    _renderFinishedSemaphore = _device.createSemaphore(semaphoreInfo);

    vk::FenceCreateInfo fenceInfo;
    fenceInfo.flags = vk::FenceCreateFlagBits::eSignaled;
    _inFlightFence = _device.createFence(fenceInfo);

    vk::CommandBufferAllocateInfo allocInfo;
    allocInfo.commandPool = commandPool;
    allocInfo.level = vk::CommandBufferLevel::ePrimary;
    allocInfo.commandBufferCount = 1;
    _commandBuffer = _device.allocateCommandBuffers(allocInfo)[0];
}

void FrameResources::cleanup() {
    if (_commandBuffer) {
        _commandBuffer = nullptr;
    }
    if (_inFlightFence) {
        _device.destroyFence(_inFlightFence);
        _inFlightFence = nullptr;
    }
    if (_renderFinishedSemaphore) {
        _device.destroySemaphore(_renderFinishedSemaphore);
        _renderFinishedSemaphore = nullptr;
    }
    if (_imageAvailableSemaphore) {
        _device.destroySemaphore(_imageAvailableSemaphore);
        _imageAvailableSemaphore = nullptr;
    }
    _device = nullptr;
}

vk::Semaphore FrameResources::imageAvailableSemaphore() const {
    return _imageAvailableSemaphore;
}

vk::Semaphore FrameResources::renderFinishedSemaphore() const {
    return _renderFinishedSemaphore;
}

vk::Fence FrameResources::inFlightFence() const {
    return _inFlightFence;
}

vk::CommandBuffer FrameResources::commandBuffer() const {
    return _commandBuffer;
}
