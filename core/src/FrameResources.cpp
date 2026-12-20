#include "mew/vulkan/FrameResources.h"

#include <stdexcept>

FrameResources::FrameResources() {}

FrameResources::~FrameResources() {
    cleanup();
}

void FrameResources::init(vk::Device device, vk::CommandPool commandPool, u32 frameCount) {
    _device = device;
    _frames.resize(frameCount);

    vk::FenceCreateInfo fenceInfo;
    fenceInfo.flags = vk::FenceCreateFlagBits::eSignaled;

    for (auto& frame : _frames) {
        frame.inFlightFence = _device.createFence(fenceInfo);
    }

    vk::CommandBufferAllocateInfo allocInfo;
    allocInfo.commandPool = commandPool;
    allocInfo.level = vk::CommandBufferLevel::ePrimary;
    allocInfo.commandBufferCount = frameCount;

    auto commandBuffers = _device.allocateCommandBuffers(allocInfo);
    for (u32 i = 0; i < frameCount; ++i) {
        _frames[i].commandBuffer = commandBuffers[i];
    }
}

void FrameResources::cleanup() {
    for (auto& frame : _frames) {
        if (frame.inFlightFence) {
            _device.destroyFence(frame.inFlightFence);
        }
    }
    _frames.clear();
    _device = nullptr;
}

u32 FrameResources::frameCount() const {
    return static_cast<u32>(_frames.size());
}

void FrameResources::waitForFrame(u32 frameIndex) {
    auto result = _device.waitForFences({_frames[frameIndex].inFlightFence}, VK_TRUE, ~0ULL);
    if (result != vk::Result::eSuccess) {
        throw std::runtime_error("failed to wait for fence");
    }
}

void FrameResources::resetFence(u32 frameIndex) {
    _device.resetFences({_frames[frameIndex].inFlightFence});
}

vk::Fence FrameResources::inFlightFence(u32 frameIndex) const {
    return _frames[frameIndex].inFlightFence;
}

vk::CommandBuffer FrameResources::commandBuffer(u32 frameIndex) const {
    return _frames[frameIndex].commandBuffer;
}
