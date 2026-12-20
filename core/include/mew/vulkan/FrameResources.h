#pragma once

#include "mew/core/Types.h"

#include <vulkan/vulkan.hpp>
#include <vector>

class FrameResources {
public:
    FrameResources();
    ~FrameResources();

    FrameResources(const FrameResources&) = delete;
    FrameResources& operator=(const FrameResources&) = delete;

    void init(vk::Device device, vk::CommandPool commandPool, u32 frameCount);
    void cleanup();

    u32 frameCount() const;
    void waitForFrame(u32 frameIndex);
    void resetFence(u32 frameIndex);

    vk::Fence inFlightFence(u32 frameIndex) const;
    vk::CommandBuffer commandBuffer(u32 frameIndex) const;

private:
    struct Frame {
        vk::Fence inFlightFence;
        vk::CommandBuffer commandBuffer;
    };

    vk::Device _device;
    std::vector<Frame> _frames;
};
